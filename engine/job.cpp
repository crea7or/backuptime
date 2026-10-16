#include "stdafx.h"

#include "job.h"

#include <stdexcept>

#include "chain.h"

namespace backup {
namespace engine {
namespace {
std::atomic<size_t> active_workers{0};

bool ReserveWorker() {
  size_t count = active_workers.load();
  while (count < Job::WorkerLimit())
    if (active_workers.compare_exchange_weak(count, count + 1))
      return true;
  return false;
}

class ExecutionTransfer : public Transfer {
 public:

  ExecutionTransfer(const domain::Definition& action, AdvancedFilter* progress, Runtime& runtime, size_t index, bool* reporting_failed)
      : runtime_(runtime), index_(index), reporting_failed_(reporting_failed) {
    const auto& fields = action.fields();
    options_.only_changed = progress->GetOptionOnlyNewAndModified();
    options_.full_backup = progress->DoFullBackup();
    options_.last_backup = progress->GetTimeOfLastBackup();
    options_.verify_contents = picojson::getBool(fields, "copy_verify_contents", false);
    options_.allow_decrypted = picojson::getBool(fields, "copy_allow_decrypted_destination", true);
    options_.delete_extra = picojson::getBool(fields, "sync_delete_extra", true);
    options_.replace_read_only = picojson::getBool(fields, "sync_replace_read_only", false);
  }

  TransferOptions Options() override {
    return options_;
  }

  void CountFileCopied() override {
    ++copied_;
  }

  void CountFileNotCopied() override {
    ++failed_;
  }

  void AddCopiedSize(DWORD64 bytes) override {
    copied_bytes_ += bytes;
  }

  TransferStatistics Statistics() const override {
    return {copied_, failed_, copied_bytes_};
  }

  void OnFileCheckpoint(file_ops::Checkpoint point, const std::wstring& path) override {
    runtime_.Checkpoint(index_, point, path);
  }

  void ReportEvent(const Report& value) override {
    Report report = value;
    report.action_index = index_;
    report.success = report.success || report.code == EventCode::copied || report.code == EventCode::archived;
    const DWORD error = GetLastError();
    try {
      runtime_.Emit(report);
    } catch (...) {
      if (reporting_failed_)
        *reporting_failed_ = true;
    }
    SetLastError(error);
  }

  uint64_t copied_ = 0, failed_ = 0, copied_bytes_ = 0;

 private:

  Runtime& runtime_;
  size_t index_;
  TransferOptions options_;
  bool* reporting_failed_;
};

bool IsFileAction(domain::Kind kind) {
  return kind == domain::Kind::copy || kind == domain::Kind::sync || kind == domain::Kind::archive || kind == domain::Kind::remove;
}

class ResolvingFolders {
 public:

  bool Load(const std::vector<domain::Definition>& values, Runtime& runtime, const EventContext& event) {
    for (const auto& value : values) {
      std::wstring path, absolute;
      if (file_ops::Cancelled())
        return file_ops::Fail(L"resolve_folder", L"", ERROR_CANCELLED);
      if (!runtime.ResolveFolder(value, event, &path) || !file_ops::OrdinaryPath(path.c_str(), &absolute))
        return file_ops::Fail(L"resolve_folder", path, ERROR_INVALID_NAME);
      // Owner workers must never interpret a persisted path against the broker's
      // working directory or an inherited per-drive current directory.
      owned_.emplace_back(new ResolvedFolder(value, std::move(absolute)));
      folders_.push_back(owned_.back().get());
    }
    return true;
  }

  std::vector<std::unique_ptr<ResolvedFolder>> owned_;
  Folders folders_;
};
}  // namespace

bool ExecuteFile(const domain::Definition& action,
                 Runtime& runtime,
                 const Cancellation* cancellation,
                 const EventContext& event,
                 AdvancedFilter* progress,
                 size_t action_index,
                 ScanStatistics* statistics,
                 bool* reporting_failed) {
  if (!progress || !IsFileAction(action.kind()))
    return file_ops::Fail(L"invalid_file_action", L"", ERROR_INVALID_PARAMETER);

  class NeverCancelled : public Cancellation {
   public:

    bool IsCancelled() const override {
      return false;
    }
  } never;

  auto lease = runtime.AcquireFileLease(cancellation ? *cancellation : never);
  if (!lease)
    return false;
  file_ops::Operation operation(cancellation);
  if (!operation)
    return false;
  FILETIME now = runtime.Now();
  progress->CalculateFullBackup(&now);
  ResolvingFolders sources, targets;
  if (!sources.Load(action.children("source_folders"), runtime, event) ||
      !targets.Load(action.children("destination_folders"), runtime, event))
    return false;
  ExecutionTransfer transfer(action, progress, runtime, action_index, reporting_failed);
  bool success = false;
  switch (action.kind()) {
    case domain::Kind::copy:
      success = CopyFiles(&transfer, sources.folders_, targets.folders_);
      break;
    case domain::Kind::remove:
      success = DeleteFiles(&transfer,
                            sources.folders_,
                            picojson::getBool(action.fields(), "delete_folders", false),
                            picojson::getBool(action.fields(), "delete_read_only", false));
      break;
    case domain::Kind::archive: {
      std::wstring name;
      if (!runtime.ArchiveName(action, &name))
        return file_ops::Fail(L"archive_name", L"", ERROR_INVALID_NAME);
      // Host-generated names are a filename, not a way around destination guards.
      if (name.empty() || name == L"." || name == L".." || name.find_first_of(L"\\/:") != std::wstring::npos)
        return file_ops::Fail(L"archive_name", name, ERROR_INVALID_NAME);
      success = ArchiveFiles(&transfer, sources.folders_, targets.folders_, name, [&runtime](CE7Zip* archive, LPCWSTR path) {
        return runtime.WriteArchive(archive, path) ? TRUE : FALSE;
      });
      break;
    }
    case domain::Kind::sync: {
      if (sources.folders_.size() != 1 || targets.folders_.size() != 1)
        return file_ops::Fail(L"sync_folders", L"", ERROR_INVALID_PARAMETER);
      std::wstring source, target;
      ScanStatistics local_statistics;
      success = file_ops::OrdinaryPath(sources.folders_[0]->Path(), &source) &&
                file_ops::OrdinaryPath(targets.folders_[0]->Path(), &target) &&
                Synchronize(
                    &transfer,
                    sources.folders_[0],
                    source,
                    target,
                    [&transfer](file_ops::Checkpoint point, const std::wstring& path) {
                      transfer.OnFileCheckpoint(point, path);
                    },
                    statistics ? statistics : &local_statistics);
      break;
    }
    default:
      break;
  }
  success = success && !file_ops::Cancelled();
  if (success && action.kind() != domain::Kind::remove)
    progress->UpdateValues(&now);
  return success;
}

Job::Job(const domain::Definition& schedule,
         Runtime& runtime,
         EventContext event,
         const std::vector<std::shared_ptr<AdvancedFilter>>& targets)
    : schedule_(schedule), runtime_(runtime), event_(std::move(event)) {
  if (schedule_.kind() != domain::Kind::schedule || (!targets.empty() && targets.size() != schedule_.children("actions").size()))
    throw std::invalid_argument("invalid engine job snapshot");
  for (size_t i = 0; i < schedule_.children("actions").size(); ++i) {
    auto state = std::make_unique<AdvancedFilter>();
    auto fields = schedule_.children("actions")[i].Save();
    if (!targets.empty() && targets[i]) {
      picojson::object current;
      targets[i]->AdvancedFilter::Save(current);
      for (const char* key : {"time_of_last_backup", "time_of_last_full_backup", "backups_since_full_source"})
        fields[key] = current.at(key);
    }
    if (!state->Load(fields))
      throw std::invalid_argument("invalid engine progress snapshot");
    if (!targets.empty() && targets[i])
      state->BindJobProgress(*targets[i]);
    progress_.push_back(std::move(state));
  }
}

Job::~Job() {
  RequestCancel();
  JoinWorker();
}

bool Job::Start() {
  std::lock_guard<std::mutex> lock(lifecycle_);
  if (started_ || !ReserveWorker())
    return false;
  started_ = true;
  try {
    worker_ = std::thread([this] {
      Execute();
      --active_workers;
      finished_.store(true);
    });
    worker_id_ = worker_.get_id();
  } catch (...) {
    --active_workers;
    started_ = false;
    throw;
  }
  return true;
}

JobResult Job::Join() {
  {
    std::lock_guard<std::mutex> lock(lifecycle_);
    if (!started_)
      return {};
  }
  JoinWorker();
  return result_;
}

void Job::JoinWorker() {
  {
    std::lock_guard<std::mutex> lock(lifecycle_);
    if (worker_id_ == std::this_thread::get_id())
      throw std::logic_error("engine job cannot join itself");
  }
  std::lock_guard<std::mutex> joining(joining_);
  std::thread worker;
  {
    std::lock_guard<std::mutex> lock(lifecycle_);
    worker = std::move(worker_);
  }
  // Runtime callbacks may reenter Start/RequestCancel. Never retain the
  // lifecycle lock while waiting for an external backend to finish.
  if (worker.joinable())
    worker.join();
}

bool Job::Emit(const Report& report) noexcept {
  const DWORD error = GetLastError();
  try {
    runtime_.Emit(report);
  } catch (...) {
    result_.reporting_failed = true;
  }
  SetLastError(error);
  return !result_.reporting_failed;
}

void Job::Execute() noexcept {
  const HRESULT initialized = CoInitializeEx(nullptr, COINIT_MULTITHREADED);

  struct ComCleanup {
    HRESULT result;

    ~ComCleanup() {
      if (SUCCEEDED(result))
        CoUninitialize();
    }
  } com{initialized};

  try {
    if (FAILED(initialized))
      throw std::runtime_error("engine COM initialization failed");
    const auto chain = RunChain(schedule_.children("actions").size(), *this, [&](size_t i) {
      const auto& action = schedule_.children("actions")[i];
      Report started{EventCode::action_started};
      started.action_index = i;
      Emit(started);
      file_ops::ResetFailureDiagnostic();
      SetLastError(ERROR_SUCCESS);
      bool success = false;
      try {
        if (IsCancelled())
          SetLastError(ERROR_CANCELLED);
        else if (IsFileAction(action.kind()))
          success = ExecuteFile(action, runtime_, this, event_, progress_[i].get(), i, nullptr, &result_.reporting_failed);
        else if (action.kind() == domain::Kind::pause)
          success = runtime_.Wait(static_cast<DWORD>(picojson::getInt64(action.fields(), "milliseconds", 0)), *this);
        else
          success = runtime_.ExternalAction(action, *this);
      } catch (...) {
        if (!file_ops::GetFailureDiagnostic().stage)
          file_ops::Fail(L"action_exception", L"", ERROR_UNHANDLED_EXCEPTION);
      }
      const DWORD error = GetLastError();
      const auto diagnostic = file_ops::GetFailureDiagnostic();
      ActionResult completed;
      // Completion is committed inside the action. A later cancellation stops
      // the next action; it cannot retroactively undo a completed publication.
      completed.success = success;
      if (!completed.success) {
        completed.error = diagnostic.error ? diagnostic.error : (IsCancelled() ? ERROR_CANCELLED : (error ? error : ERROR_GEN_FAILURE));
        completed.stage = diagnostic.stage ? diagnostic.stage : L"action_failed";
        completed.path = diagnostic.path;
        completed.path_attributes = diagnostic.stage ? diagnostic.path_attributes : INVALID_FILE_ATTRIBUTES;
      }
      result_.actions.push_back(completed);
      Report report{EventCode::action_finished};
      report.action_index = i;
      report.success = completed.success;
      report.error = completed.error;
      report.stage = completed.stage;
      report.source = completed.path;
      report.path_attributes = completed.path_attributes;
      Emit(report);
      if (!completed.success)
        result_.error = completed.error;
      return completed.success;
    });
    result_.success = chain.success;
    result_.cancelled = chain.cancelled;
    if (chain.cancelled && !result_.error)
      result_.error = ERROR_CANCELLED;
    for (const auto& progress : progress_) {
      picojson::object values;
      progress->Save(values);
      result_.progress.push_back(std::move(values));
    }
    Report report{EventCode::job_finished};
    report.success = result_.success;
    report.error = result_.error;
    Emit(report);
  } catch (...) {
    result_.success = false;
    result_.error = ERROR_UNHANDLED_EXCEPTION;
  }
}
}  // namespace engine
}  // namespace backup
