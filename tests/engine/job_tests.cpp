#include "stdafx.h"

#include <chrono>
#include <thread>

#include "fixture_adapter.h"

namespace {
using backup::domain::Definition;
using backup::domain::Kind;
using EngineJob = backup::engine::Job;
using backup::engine::Cancellation;
using backup::engine::EventCode;
using backup::engine::EventContext;
using backup::engine::JobResult;
using backup::engine::Report;

class Signal {
 public:

  Signal() : handle_(CreateEvent(nullptr, TRUE, FALSE, nullptr)) {
    Check(handle_ != nullptr, "signal creation");
  }

  ~Signal() {
    CloseHandle(handle_);
  }

  void Set() {
    Check(SetEvent(handle_), "signal set");
  }

  bool Wait(DWORD timeout = 3000) {
    return WaitForSingleObject(handle_, timeout) == WAIT_OBJECT_0;
  }

  HANDLE handle_;
};

std::wstring Directory() {
  GUID guid = {};
  wchar_t token[40] = {}, full[MAX_PATH] = {};
  Check(SUCCEEDED(CoCreateGuid(&guid)) && StringFromGUID2(guid, token, 40) > 0, "unit fixture token");
  const std::wstring relative = L"..\\..\\tests\\engine-unit-" + std::wstring(token);
  Check(GetFullPathName(relative.c_str(), MAX_PATH, full, nullptr) > 0 && CreateDirectory(full, nullptr), "unit fixture directory");
  return full;
}

void Write(const std::wstring& path, const std::string& bytes) {
  std::ofstream file(path.c_str(), std::ios::binary | std::ios::trunc);
  file.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
  file.close();
  Check(!file.fail(), "unit fixture write");
}

std::string Read(const std::wstring& path) {
  std::ifstream file(path.c_str(), std::ios::binary);
  Check(file.good(), "unit fixture read");
  return {std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
}

Definition Model(const picojson::object& object) {
  Definition value;
  Check(Definition::Load(object, &value), "unit definition");
  return value;
}

Definition Folder(const std::wstring& path) {
  return Model(FilesFolder(path.c_str()).Save());
}

Definition FileAction(Kind kind, const std::wstring& source, const std::wstring& target = L"") {
  auto folder = Folder(source);
  Check(folder.SetField("content_only", picojson::value(true)), "unit content policy");
  picojson::object fields{{"type", picojson::value(static_cast<int64_t>(kind))},
                          {"source_folders", picojson::value(picojson::array{picojson::value(folder.Save())})}};
  if (kind != Kind::remove)
    fields["destination_folders"] = picojson::value(picojson::array{picojson::value(Folder(target).Save())});
  fields["copy_allow_decrypted_destination"] = picojson::value(false);
  return Model(fields);
}

Definition External(Kind kind) {
  return Model({{"type", picojson::value(static_cast<int64_t>(kind))}, {"milliseconds", picojson::value(int64_t{23})}});
}

Definition Schedule(const std::vector<Definition>& actions) {
  picojson::array values;
  for (const auto& action : actions)
    values.emplace_back(action.Save());
  return Model(
      {{"type", picojson::value(int64_t{3})}, {"actions", picojson::value(values)}, {"events", picojson::value(picojson::array())}});
}

uint64_t Ticks(FILETIME value) {
  return (uint64_t(value.dwHighDateTime) << 32) | value.dwLowDateTime;
}

class Runtime : public backup::engine::WindowsRuntime {
 public:

  explicit Runtime(std::wstring library = L"") : WindowsRuntime(std::move(library)) {
  }

  void Emit(const Report& value) override {
    if (throw_report_)
      throw std::runtime_error("report sink unavailable");
    reports_.push_back(value);
    if (value.code == EventCode::action_finished)
      usage_ = file_ops::GetResourceUsage();
    SetLastError(ERROR_BUSY);  // Reporting must not overwrite native evidence.
  }

  FILETIME Now() override {
    return FILETIME{0x12345678, 0x01dc0000};
  }

  bool WriteArchive(CE7Zip* archive, LPCWSTR path) override {
    archive_counts_.push_back(archive->GetFileCount());
    if (archive_failure_) {
      SetLastError(ERROR_DISK_FULL);
      return false;
    }
    Write(path, "mock archive");
    return true;
  }

  bool ExternalAction(const Definition& action, const Cancellation& cancellation) override {
    ULONG_PTR context = 0;
    Check(SUCCEEDED(CoGetContextToken(&context)), "engine worker has COM state");
    external_calls_.push_back(action.kind());
    return external_ ? external_(action, cancellation) : !cancellation.IsCancelled();
  }

  bool Wait(DWORD milliseconds, const Cancellation& cancellation) override {
    waits_.push_back(milliseconds);
    return WindowsRuntime::Wait(0, cancellation);
  }

  bool ArchiveName(const Definition& action, std::wstring* name) override {
    if (unsafe_archive_name_) {
      *name = L"..\\escape.7z";
      return true;
    }
    return WindowsRuntime::ArchiveName(action, name);
  }

  void Checkpoint(size_t index, file_ops::Checkpoint point, const std::wstring& path) override {
    if (observe_)
      observe_(index, point, path);
  }

  std::vector<Report> reports_;
  std::vector<Kind> external_calls_;
  std::vector<DWORD> waits_;
  std::vector<int> archive_counts_;
  file_ops::ResourceUsage usage_ = {};
  std::function<bool(const Definition&, const Cancellation&)> external_;
  std::function<void(size_t, file_ops::Checkpoint, const std::wstring&)> observe_;
  bool throw_report_ = false, archive_failure_ = false, unsafe_archive_name_ = false;
};

JobResult Run(const Definition& schedule, Runtime& runtime) {
  EngineJob job(schedule, runtime);
  Check(job.Start() && !job.Start(), "job starts once");
  auto result = job.Join();
  Check(job.Finished() && job.Join().success == result.success, "joined completion and idempotent join");
  return result;
}

void TestFactoryAndSnapshot() {
  const auto base = Directory(), source = base + L"\\source";
  Check(CEFile::CreateFolder(source.c_str()), "job source");
  Write(source + L"\\data", "authoritative");
  Runtime runtime;
  auto copy = FileAction(Kind::copy, source, base + L"\\copy");
  auto archive = FileAction(Kind::archive, source, base + L"\\archive");
  Check(copy.ReplaceChildren("destination_folders", {Folder(base + L"\\copy"), Folder(base + L"\\copy-second")}) &&
            archive.ReplaceChildren("destination_folders", {Folder(base + L"\\archive"), Folder(base + L"\\archive-second")}),
        "two-destination summary fixture");
  auto definition = Schedule({copy,
                              FileAction(Kind::sync, source, base + L"\\sync"),
                              archive,
                              External(Kind::pause),
                              External(Kind::execute),
                              External(Kind::sound),
                              External(Kind::message),
                              External(Kind::power),
                              FileAction(Kind::remove, source)});
  EngineJob job(definition, runtime);
  Check(definition.ReplaceChildren("actions", {}), "replace source after job snapshot");
  Check(job.Start(), "snapshot start");
  const auto result = job.Join();
  Check(result.success && result.actions.size() == 9 &&
            runtime.external_calls_ == std::vector<Kind>({Kind::execute, Kind::sound, Kind::message, Kind::power}) &&
            runtime.waits_ == std::vector<DWORD>{23} && runtime.archive_counts_ == std::vector<int>({1, 1}),
        "all nine actions dispatched through explicit backends in order");
  for (const auto& action : result.actions)
    Check(action.success && !action.error, "successful action results");
  Check(Read(base + L"\\copy\\data") == "authoritative" && Read(base + L"\\sync\\data") == "authoritative" &&
            Read(base + L"\\copy-second\\data") == "authoritative" && Read(base + L"\\archive\\Untitled.7z") == "mock archive" &&
            Read(base + L"\\archive-second\\Untitled.7z") == "mock archive" && !CEFile::IsExist((source + L"\\data").c_str()),
        "snapshot file effects and copy-before-delete");
  Check(runtime.usage_.directory_handles == 0 && runtime.usage_.copy_stream_handles == 0,
        "worker released guards before completion report");
  size_t finished = 0;
  for (const auto& report : runtime.reports_)
    if (report.code == EventCode::action_finished)
      Check(report.action_index == finished++, "ordered progress events");
  Check(finished == 9 && runtime.reports_.back().code == EventCode::job_finished && runtime.reports_.back().success, "terminal job report");
  std::vector<EventCode> summaries;
  for (const auto& report : runtime.reports_)
    if (report.code == EventCode::copy_summary || report.code == EventCode::archive_summary || report.code == EventCode::delete_summary) {
      summaries.push_back(report.code);
      Check(report.success && report.statistics.copied == 1 && report.statistics.failed == 0 && report.statistics.bytes == 13 &&
                !report.target.empty(),
            "per-destination summary retains exact file counts and source bytes");
      if (report.code == EventCode::archive_summary)
        Check(report.output_bytes == 12, "archive summary retains checked output size");
    }
  Check(summaries == std::vector<EventCode>({EventCode::copy_summary,
                                             EventCode::copy_summary,
                                             EventCode::archive_summary,
                                             EventCode::archive_summary,
                                             EventCode::delete_summary}),
        "all legacy file summaries remain available as structured reports");
}

void TestFailureAndDiagnostics() {
  for (int scenario = 0; scenario < 5; ++scenario) {
    const auto base = Directory(), source = base + L"\\source", target = base + L"\\target";
    Check(CEFile::CreateFolder(source.c_str()), "failure source");
    Write(source + L"\\keep", "source must survive");
    Runtime runtime;
    Definition first;
    if (scenario == 0)
      first = FileAction(Kind::copy, base + L"\\missing", target);
    if (scenario == 1) {
      first = External(Kind::execute);
      runtime.external_ = [](const Definition&, const Cancellation&) {
        SetLastError(ERROR_ACCESS_DENIED);
        return false;
      };
    }
    if (scenario == 2) {
      first = External(Kind::execute);
      runtime.external_ = [](const Definition&, const Cancellation&) -> bool {
        throw std::runtime_error("backend failure");
      };
    }
    if (scenario == 3) {
      first = FileAction(Kind::archive, source, target);
      runtime.archive_failure_ = true;
    }
    if (scenario == 4) {
      first = FileAction(Kind::archive, source, target);
      runtime.unsafe_archive_name_ = true;
    }
    const auto result = Run(Schedule({first, FileAction(Kind::remove, source), External(Kind::power)}), runtime);
    Check(!result.success && result.actions.size() == 1 && !result.actions[0].success && result.error && !result.actions[0].stage.empty(),
          "first failure stops chain with structured evidence");
    Check(Read(source + L"\\keep") == "source must survive" &&
              runtime.external_calls_.size() == static_cast<size_t>(scenario == 1 || scenario == 2),
          "failure suppresses delete and power");
    if (scenario == 1)
      Check(result.error == ERROR_ACCESS_DENIED, "logging did not replace backend error");
    if (scenario == 2)
      Check(result.error == ERROR_UNHANDLED_EXCEPTION && result.actions[0].stage == L"action_exception", "exception outcome");
    if (scenario == 3)
      Check(result.error == ERROR_DISK_FULL, "archive writer error survives cleanup and reporting");
    if (scenario == 4)
      Check(result.error == ERROR_INVALID_NAME && !CEFile::IsExist(target.c_str()), "unsafe host archive name rejected before writes");
  }
  Runtime reporting;
  reporting.throw_report_ = true;
  auto result = Run(Schedule({External(Kind::execute)}), reporting);
  Check(result.success && result.reporting_failed && result.actions.size() == 1,
        "report sink failure remains explicit and preserves execution outcome");

  const auto base = Directory(), source = base + L"\\source", target = base + L"\\target";
  Check(CEFile::CreateFolder(source.c_str()) && CEFile::CreateFolder(target.c_str()), "diagnostic roots");
  Write(source + L"\\keep", "authoritative source");
  Write(target + L"\\keep", "old target");
  const auto locked_path = target + L"\\keep";
  const HANDLE handle = CreateFile(locked_path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
  Check(handle != INVALID_HANDLE_VALUE, "diagnostic target lock");

  struct HandleCleanup {
    HANDLE handle;

    ~HandleCleanup() {
      CloseHandle(handle);
    }
  } close{handle};

  Runtime locked;
  result = Run(Schedule({FileAction(Kind::copy, source, target), FileAction(Kind::remove, source)}), locked);
  Check(!result.success && result.actions.size() == 1 && result.actions[0].path == locked_path &&
            result.actions[0].path_attributes != INVALID_FILE_ATTRIBUTES &&
            (result.error == ERROR_SHARING_VIOLATION || result.error == ERROR_ACCESS_DENIED) && Read(locked_path) == "old target" &&
            Read(source + L"\\keep") == "authoritative source",
        "native path, attributes and error survive worker cleanup without later deletion");
  bool reported = false;
  for (const auto& report : locked.reports_)
    if (report.code == EventCode::action_finished) {
      reported = true;
      Check(!report.success && report.source == locked_path && report.error == result.error &&
                report.path_attributes == result.actions[0].path_attributes,
            "completion report retains native evidence");
    }
  Check(reported, "native failure completion report");
}

void TestCancellationAndLifetime() {
  Runtime runtime;
  EngineJob cancelled(Schedule({External(Kind::pause), External(Kind::power)}), runtime);
  cancelled.RequestCancel();
  Check(cancelled.Start(), "pre-cancelled start");
  auto result = cancelled.Join();
  Check(!result.success && result.cancelled && result.error == ERROR_CANCELLED && result.actions.empty() && runtime.waits_.empty(),
        "pre-cancelled job has no effects");
  EngineJob empty(Schedule({}), runtime);
  empty.RequestCancel();
  Check(empty.Start() && empty.Join().cancelled, "empty pre-cancelled job");
  Signal entered, finished;
  Runtime blocking;
  blocking.external_ = [&](const Definition&, const Cancellation& token) {
    entered.Set();
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(3);
    while (!token.IsCancelled() && std::chrono::steady_clock::now() < deadline)
      std::this_thread::yield();
    finished.Set();
    return !token.IsCancelled();
  };
  auto job = std::make_unique<EngineJob>(Schedule({External(Kind::execute), External(Kind::power)}), blocking);
  Check(job->Start() && entered.Wait(), "controlled worker entered");
  job.reset();
  Check(finished.Wait(0) && blocking.external_calls_.size() == 1, "destructor cancelled and joined before releasing snapshot");
  const auto base = Directory(), source = base + L"\\source", target = base + L"\\target";
  Check(CEFile::CreateFolder(source.c_str()), "queued source");
  Write(source + L"\\keep", "source");
  Runtime queued;
  EngineJob waiting(Schedule({FileAction(Kind::copy, source, target), External(Kind::power)}), queued);
  {
    file_ops::Operation held(nullptr);
    Check(static_cast<bool>(held), "lease held by another caller");
    Check(waiting.Start(), "queued job start");
    waiting.RequestCancel();
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(3);
    while (!waiting.Finished() && std::chrono::steady_clock::now() < deadline)
      std::this_thread::yield();
    Check(waiting.Finished(), "queued cancellation completed before lease release");
    result = waiting.Join();
    Check(!result.success && result.cancelled && queued.external_calls_.empty() && !CEFile::IsExist(target.c_str()),
          "queued cancellation has no writes or later actions");
  }
}

void TestWorkerAdmission() {
  Signal release;
  std::vector<std::unique_ptr<Runtime>> runtimes;
  std::vector<std::unique_ptr<EngineJob>> jobs;
  for (size_t i = 0; i < EngineJob::WorkerLimit(); ++i) {
    auto runtime = std::make_unique<Runtime>();
    runtime->external_ = [&](const Definition&, const Cancellation& cancellation) {
      const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
      while (!cancellation.IsCancelled() && std::chrono::steady_clock::now() < deadline)
        if (release.Wait(25))
          return true;
      return false;
    };
    auto job = std::make_unique<EngineJob>(Schedule({External(Kind::execute)}), *runtime);
    Check(job->Start(), "four engine execution workers admitted");
    runtimes.push_back(std::move(runtime));
    jobs.push_back(std::move(job));
  }
  Runtime retry_runtime;
  EngineJob retry(Schedule({External(Kind::execute)}), retry_runtime);
  Check(!retry.Start() && !retry.Start() && !retry.Finished(), "rejected engine admission retains owned snapshot for retry");
  jobs[0]->RequestCancel();
  Check(!jobs[0]->Join().success, "cancelled worker joined before slot reuse");
  Check(retry.Start() && retry.Join().success && retry_runtime.external_calls_.size() == 1,
        "worker admission recovers without duplicate execution");
  release.Set();
  for (size_t i = 1; i < jobs.size(); ++i)
    Check(jobs[i]->Join().success, "remaining workers retain ownership after another cancellation");
}

void TestProgressAndCancellation() {
  const auto base = Directory(), source = base + L"\\source", target = base + L"\\target";
  Check(CEFile::CreateFolder(source.c_str()) && CEFile::CreateFolder(target.c_str()), "progress roots");
  Write(source + L"\\data", "source data");
  Write(target + L"\\data", "target edit");
  WIN32_FIND_DATA metadata;
  Check(backup::engine::Status((source + L"\\data").c_str(), &metadata), "progress source metadata");
  const HANDLE file = CreateFile((target + L"\\data").c_str(), FILE_WRITE_ATTRIBUTES, 0, nullptr, OPEN_EXISTING, 0, nullptr);
  Check(file != INVALID_HANDLE_VALUE && SetFileTime(file, nullptr, nullptr, &metadata.ftLastWriteTime), "equal target metadata");
  CloseHandle(file);
  auto action = FileAction(Kind::sync, source, target);
  picojson::object fields = action.Save();
  fields["only_new_and_modified"] = picojson::value(true);
  fields["copy_full_source_every_value"] = picojson::value(int64_t{3});
  fields["backups_since_full_source"] = picojson::value(int64_t{2});
  const int64_t baseline = 132000000000000000;
  fields["time_of_last_backup"] = fields["time_of_last_full_backup"] = picojson::value(baseline);
  action = Model(fields);
  auto progress = std::make_shared<AdvancedFilter>();
  Check(progress->Load(fields), "live progress initial load");
  progress->SetBackupsSinceFullSource(3);  // Newer than persisted configuration.
  Runtime runtime;
  EngineJob job(Schedule({action}), runtime, {}, {progress});
  Check(job.Start(), "live progress start");
  const auto result = job.Join();
  Check(result.success && Read(target + L"\\data") == "source data" && progress->GetBackupsSinceFullSource() == 0 &&
            Ticks(progress->GetTimeOfLastBackup()) == Ticks(runtime.Now()),
        "snapshot uses current progress for full backup and publishes completion");
  Write(source + L"\\data", "new source bytes");
  Write(target + L"\\extra", "retain on failure");
  const auto previous = progress->GetTimeOfLastBackup();
  EngineJob* current = nullptr;
  Runtime cancelling;
  cancelling.observe_ = [&](size_t, file_ops::Checkpoint point, const std::wstring&) {
    if (point == file_ops::Checkpoint::temporary_copied)
      current->RequestCancel();
  };
  EngineJob interrupted(
      Schedule({action, FileAction(Kind::remove, source), External(Kind::power)}), cancelling, {}, {progress, nullptr, nullptr});
  current = &interrupted;
  Check(interrupted.Start(), "cancel transfer start");
  const auto failure = interrupted.Join();
  Check(!failure.success && failure.cancelled && failure.actions.size() == 1 && Read(target + L"\\data") == "source data" &&
            Read(target + L"\\extra") == "retain on failure" && Read(source + L"\\data") == "new source bytes" &&
            Ticks(progress->GetTimeOfLastBackup()) == Ticks(previous),
        "cancelled copy preserves source, target, pruning and live progress");
  Runtime throwing;
  throwing.throw_report_ = true;
  EngineJob reported(Schedule({FileAction(Kind::copy, source, base + L"\\reported")}), throwing);
  Check(reported.Start() && reported.Join().reporting_failed, "native per-file reporting failures are retained");
  auto owner = std::make_shared<AdvancedFilter>();
  std::weak_ptr<AdvancedFilter> weak = owner;
  Runtime detached;
  EngineJob survivor(Schedule({FileAction(Kind::copy, source, base + L"\\detached")}), detached, {}, {owner});
  owner.reset();
  Check(weak.expired() && survivor.Start() && survivor.Join().success,
        "snapshot weak progress target does not extend deleted owner lifetime");
}

void TestRuntimeProviders() {
  Runtime runtime;
  auto folder = Folder(L"C:\\plain");
  std::wstring path;
  Check(runtime.ResolveFolder(folder, {}, &path) && path == L"C:\\plain", "plain resolver");
  auto fields = folder.Save();
  fields["type"] = picojson::value(int64_t{7});
  fields["description"] = picojson::value(std::string("C:\\dated"));
  fields["configuration"] = picojson::value(std::string("literal:*/?"));
  folder = Model(fields);
  Check(runtime.ResolveFolder(folder, {}, &path) && path == L"C:\\dated\\literal-+--", "dynamic folder formatting and sanitization");
  for (const char* bad : {"%", "%#", "%Q", "%E"}) {
    fields["configuration"] = picojson::value(std::string(bad));
    Check(!runtime.ResolveFolder(Model(fields), {}, &path), "invalid date format fails without modal CRT errors");
  }
  fields["type"] = picojson::value(int64_t{46});
  fields["custom_type"] = picojson::value(int64_t{2});
  fields["configuration"] = picojson::value(std::string("nested\\data"));
  folder = Model(fields);
  Check(!runtime.ResolveFolder(folder, {}, &path) && runtime.ResolveFolder(folder, {L"X:\\"}, &path) && path == L"X:\\nested\\data",
        "bound device resolver");
  for (const char* suffix : {"..\\escape", "a/../escape", "C:\\redirect", "\\absolute"}) {
    fields["configuration"] = picojson::value(std::string(suffix));
    Check(!runtime.ResolveFolder(Model(fields), {L"X:\\"}, &path), "device suffix cannot escape source root");
  }
  const std::wstring variable = L"BACKUPTIME_ENGINE_" + std::to_wstring(GetCurrentProcessId());
  Check(GetEnvironmentVariable(variable.c_str(), nullptr, 0) == 0 && GetLastError() == ERROR_ENVVAR_NOT_FOUND,
        "exclusive environment fixture");

  struct EnvironmentCleanup {
    std::wstring name;

    ~EnvironmentCleanup() {
      SetEnvironmentVariable(name.c_str(), nullptr);
    }
  } cleanup{variable};

  Check(SetEnvironmentVariable(variable.c_str(), L"C:\\owner path"), "environment fixture write");
  fields["custom_type"] = picojson::value(int64_t{0});
  fields["description"] = picojson::value(std::string("ignored description"));
  fields["configuration"] = picojson::value(Utf8(L"%" + variable + L"%\\child"));
  Check(runtime.ResolveFolder(Model(fields), {}, &path) && path == L"C:\\owner path\\child", "environment uses configuration only");
  const std::wstring key_path = L"Software\\BackUpTimeEngineTests\\" + variable;
  HKEY key = nullptr;
  DWORD disposition = 0;
  Check(RegCreateKeyEx(HKEY_CURRENT_USER, key_path.c_str(), 0, nullptr, 0, KEY_SET_VALUE, nullptr, &key, &disposition) == ERROR_SUCCESS &&
            disposition == REG_CREATED_NEW_KEY,
        "exclusive HKCU fixture");

  struct RegistryCleanup {
    HKEY key;
    std::wstring path;

    ~RegistryCleanup() {
      RegCloseKey(key);
      RegDeleteKey(HKEY_CURRENT_USER, path.c_str());
    }
  } registry{key, key_path};

  const wchar_t value[] = L"C:\\registry owner";
  Check(RegSetValueEx(key, L"folder", 0, REG_SZ, reinterpret_cast<const BYTE*>(value), sizeof(value)) == ERROR_SUCCESS, "registry value");
  fields["custom_type"] = picojson::value(int64_t{1});
  fields["description"] = picojson::value(std::string("folder"));
  fields["configuration"] = picojson::value(Utf8(key_path));
  Check(runtime.ResolveFolder(Model(fields), {}, &path) && path == value, "registry key and value preserve legacy mapping");
  const DWORD number = 17;
  Check(RegSetValueEx(key, L"folder", 0, REG_DWORD, reinterpret_cast<const BYTE*>(&number), sizeof(number)) == ERROR_SUCCESS,
        "nonstring value");
  Check(!runtime.ResolveFolder(Model(fields), {}, &path), "registry nonstring rejected");
  const auto base = Directory();
  for (const wchar_t* invalid : {L"relative", L"C:drive-relative", L"%UNRESOLVED_ENGINE_FOLDER%"}) {
    Runtime invalid_runtime;
    const auto rejected = Run(Schedule({FileAction(Kind::copy, invalid, base + L"\\uncreated")}), invalid_runtime);
    Check(!rejected.success && rejected.error == ERROR_INVALID_NAME && rejected.actions[0].stage == L"resolve_folder" &&
              !CEFile::IsExist((base + L"\\uncreated").c_str()),
          "headless source resolution rejects paths dependent on a host current directory");
  }
  Runtime invalid_target;
  const auto rejected = Run(Schedule({FileAction(Kind::copy, base, L"relative-target")}), invalid_target);
  Check(!rejected.success && rejected.error == ERROR_INVALID_NAME && rejected.actions[0].stage == L"resolve_folder",
        "headless target resolution rejects relative paths before writes");
  const auto target = base + L"\\unchanged.7z";
  Write(target, "previous archive");
  Runtime relative(L"7z.dll");
  CE7Zip archive;
  Check(!relative.WindowsRuntime::WriteArchive(&archive, target.c_str()) && GetLastError() == ERROR_INVALID_NAME &&
            Read(target) == "previous archive",
        "headless runtime rejects relative archive libraries without touching output");
  file_ops::Operation operation(nullptr);
  Runtime missing(base + L"\\absent.dll");
  Check(!missing.WindowsRuntime::WriteArchive(&archive, target.c_str()) && Read(target) == "previous archive" &&
            file_ops::GetFailureDiagnostic().error == ERROR_MOD_NOT_FOUND,
        "absolute missing library keeps native error and previous output");
}
}  // namespace

void RunEngineJobTests() {
  const auto before = native_checks.load();
  TestFactoryAndSnapshot();
  TestFailureAndDiagnostics();
  TestCancellationAndLifetime();
  TestWorkerAdmission();
  TestProgressAndCancellation();
  TestRuntimeProviders();
  std::cout << "headless engine jobs/runtime passed " << native_checks.load() - before << " checks across 6 groups\n";
}
