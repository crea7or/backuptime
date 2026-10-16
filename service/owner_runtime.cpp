#include "stdafx.h"

#include "owner_runtime.h"

#include <chrono>
#include <thread>

#include "../picojson_utils.h"

namespace backup {
namespace service {
namespace {
using Value = picojson::value;
using Object = picojson::object;
using Command = contracts::Command;

bool Call(const OwnerExchange& exchange, Command command, Object body, contracts::Response* response) {
  return exchange({NewId(), command, std::move(body)}, response) && response->status == contracts::Status::ok;
}

bool Fail(DWORD error) {
  SetLastError(error);
  return false;
}
}  // namespace

OwnerRuntime::OwnerRuntime(std::wstring archive, std::string ticket, OwnerExchange exchange, ProcessExecutor process)
    : WindowsRuntime(std::move(archive)),
      ticket_(std::move(ticket)),
      exchange_(std::move(exchange)),
      process_(process ? std::move(process) : ExecuteOwnerProcess) {
}

void OwnerRuntime::Emit(const engine::Report& report) {
  if (report.code == engine::EventCode::action_started)
    action_.store(report.action_index);
  std::lock_guard<std::mutex> lock(progress_mutex_);
  progress_ = {{"index", Value(static_cast<int64_t>(report.action_index))},
               {"code", Value(static_cast<int64_t>(report.code))},
               {"error", Value(static_cast<int64_t>(report.error))},
               {"source", Value(Utf8(report.source.substr(0, 4096)))},
               {"target", Value(Utf8(report.target.substr(0, 4096)))},
               {"stage", Value(Utf8(report.stage.substr(0, 256)))}};
}

Object OwnerRuntime::Progress() {
  std::lock_guard<std::mutex> lock(progress_mutex_);
  return progress_;
}

bool OwnerRuntime::ResolveFolder(const domain::Definition& folder, const engine::EventContext& event, std::wstring* path) {
  if (!WindowsRuntime::ResolveFolder(folder, event, path))
    return false;
  if (path->size() >= 3 && (*path)[1] == L':' && GetDriveTypeW(path->substr(0, 3).c_str()) == DRIVE_REMOTE)
    return Fail(ERROR_BAD_NETPATH);
  return true;
}

bool OwnerRuntime::ExternalAction(const domain::Definition& action, const engine::Cancellation& cancellation) {
  if (cancellation.IsCancelled())
    return Fail(ERROR_CANCELLED);
  if (action.kind() == domain::Kind::execute)
    return process_(action, cancellation);
  if (action.kind() != domain::Kind::message && action.kind() != domain::Kind::sound && action.kind() != domain::Kind::power)
    return Fail(ERROR_NOT_SUPPORTED);
  const auto until = GetTickCount64() + 30000;
  while (!cancellation.IsCancelled() && GetTickCount64() < until) {
    contracts::Response response;
    if (!Call(exchange_,
              Command::run,
              {{"role", Value(std::string("worker"))},
               {"ticket", Value(ticket_)},
               {"index", Value(static_cast<int64_t>(action_.load()))},
               {"deadline", Value(static_cast<int64_t>(GetTickCount64() + 900))}},
              &response))
      return Fail(ERROR_PIPE_NOT_CONNECTED);
    const auto done = response.body.find("done"), success = response.body.find("success"), error = response.body.find("error");
    if (response.body.size() != 3 || done == response.body.end() || success == response.body.end() || error == response.body.end() ||
        !done->second.is<bool>() || !success->second.is<bool>() || !error->second.is<int64_t>() || error->second.get<int64_t>() < 0 ||
        error->second.get<int64_t>() > MAXDWORD)
      return Fail(ERROR_INVALID_DATA);
    if (done->second.get<bool>())
      return success->second.get<bool>() ? true : Fail(static_cast<DWORD>(error->second.get<int64_t>()));
    if (!Wait(25, cancellation))
      return false;
  }
  return Fail(cancellation.IsCancelled() ? ERROR_CANCELLED : ERROR_TIMEOUT);
}

bool ExecuteOwnerProcess(const domain::Definition& action, const engine::Cancellation& cancellation) {
  const auto executable = engine::Text(action.fields(), "info"), arguments = engine::Text(action.fields(), "arguments");
  std::wstring path;
  if (action.kind() != domain::Kind::execute || cancellation.IsCancelled() || !file_ops::OrdinaryPath(executable.c_str(), &path) ||
      path.size() < 4 || _wcsicmp(path.substr(path.size() - 4).c_str(), L".exe") || path.find(L'"') != std::wstring::npos)
    return Fail(ERROR_INVALID_NAME);
  std::wstring command = L"\"" + path + L"\"" + (arguments.empty() ? L"" : L" " + arguments);
  if (command.size() >= 32767)
    return Fail(ERROR_FILENAME_EXCED_RANGE);
  HANDLE raw_job = CreateJobObjectW(nullptr, nullptr);
  if (!raw_job)
    return false;
  std::shared_ptr<void> job(raw_job, CloseHandle);
  JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits = {};
  limits.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
  if (!SetInformationJobObject(raw_job, JobObjectExtendedLimitInformation, &limits, sizeof(limits)))
    return false;
  STARTUPINFOW startup = {};
  startup.cb = sizeof(startup);
  PROCESS_INFORMATION process = {};
  if (cancellation.IsCancelled())
    return Fail(ERROR_CANCELLED);
  if (!CreateProcessW(
          path.c_str(), command.data(), nullptr, nullptr, FALSE, CREATE_SUSPENDED | CREATE_NO_WINDOW, nullptr, nullptr, &startup, &process))
    return false;
  std::shared_ptr<void> owner(process.hProcess, CloseHandle), thread(process.hThread, CloseHandle);
  if (!AssignProcessToJobObject(raw_job, process.hProcess) || cancellation.IsCancelled() ||
      ResumeThread(process.hThread) == static_cast<DWORD>(-1)) {
    const DWORD error = cancellation.IsCancelled() ? ERROR_CANCELLED : GetLastError();
    TerminateProcess(process.hProcess, error);
    WaitForSingleObject(process.hProcess, 5000);
    return Fail(error);
  }
  for (;;) {
    const DWORD waited = WaitForSingleObject(process.hProcess, 25);
    if (waited == WAIT_OBJECT_0) {
      DWORD code = ERROR_GEN_FAILURE;
      if (!GetExitCodeProcess(process.hProcess, &code))
        return false;
      return code == 0 ? true : Fail(code);
    }
    if (waited != WAIT_TIMEOUT)
      return false;
    if (cancellation.IsCancelled()) {
      TerminateJobObject(raw_job, ERROR_CANCELLED);
      WaitForSingleObject(process.hProcess, 5000);
      return Fail(ERROR_CANCELLED);
    }
  }
}

int RunOwner(const std::string& ticket,
             const std::string& owner,
             OwnerExchange exchange,
             std::function<std::unique_ptr<engine::Runtime>()> factory,
             std::function<DWORD()> prepare) {
  using namespace std::chrono;
  if (!IsCapability(ticket) || !contracts::IsOwnerSid(owner) || !exchange || !factory)
    return ERROR_INVALID_PARAMETER;
  contracts::Response response;
  const Object binding{{"role", Value(std::string("worker"))}, {"ticket", Value(ticket)}};
  if (!Call(exchange, Command::get_job, binding, &response))
    return ERROR_ACCESS_DENIED;
  JobRecord record;
  const auto value = response.body.find("job"), lease = response.body.find("lease");
  if (response.body.size() != 3 || !response.body.count("job_schema") || !response.body.at("job_schema").is<int64_t>() ||
      response.body.at("job_schema").get<int64_t>() != 3 || value == response.body.end() || lease == response.body.end() ||
      !lease->second.is<std::string>() || !DecodeJob(value->second, &record) || record.snapshot.identity().owner_sid != owner ||
      record.status != JobStatus::accepted)
    return ERROR_INVALID_DATA;
  std::wstring lease_path;
  if (!file_ops::OrdinaryPath(Wide(lease->second.get<std::string>()).c_str(), &lease_path))
    return ERROR_INVALID_DATA;
  const auto fail_before_start = [&](DWORD error) {
    record.result = {};
    record.result.error = error;
    record.result.cancelled = error == ERROR_CANCELLED;
    record.status = record.result.cancelled ? JobStatus::cancelled : JobStatus::failed;
    auto report = binding;
    report["job"] = EncodeJob(record);
    Call(exchange, Command::update, std::move(report), &response);
    return static_cast<int>(error);
  };
  const auto permitted = [&]() -> DWORD {
    contracts::Response poll;
    if (!Call(exchange, Command::subscribe, binding, &poll))
      return ERROR_PIPE_NOT_CONNECTED;
    if (poll.body.size() != 1 || !poll.body.count("cancelled") || !poll.body.at("cancelled").is<bool>())
      return ERROR_INVALID_DATA;
    return poll.body.at("cancelled").get<bool>() ? ERROR_CANCELLED : ERROR_SUCCESS;
  };
  if (record.cancel_requested)
    return fail_before_start(ERROR_CANCELLED);
  const DWORD initial = permitted();
  if (initial)
    return fail_before_start(initial);
  const DWORD preparation = prepare ? prepare() : ERROR_SUCCESS;
  if (preparation)
    return fail_before_start(preparation);
  auto runtime = factory();
  if (!runtime)
    return fail_before_start(ERROR_INVALID_PARAMETER);
  auto* reporting = dynamic_cast<OwnerRuntime*>(runtime.get());
  auto worker = MakeEngineWorker(record, lease_path, std::move(runtime));
  const DWORD final_check = permitted();
  if (final_check)
    return fail_before_start(final_check);
  if (!worker || !worker->Start())
    return fail_before_start(ERROR_BUSY);
  // Runtime callbacks and this control loop can exchange concurrently; each
  // request has its own pinned connection and owns its response.
  while (!worker->Finished()) {
    contracts::Response poll;
    auto heartbeat = binding;
    if (reporting)
      heartbeat["progress"] = Value(reporting->Progress());
    if (!Call(exchange, Command::subscribe, std::move(heartbeat), &poll) || poll.body.size() != 1 || !poll.body.count("cancelled") ||
        !poll.body.at("cancelled").is<bool>() || poll.body.at("cancelled").get<bool>())
      worker->Cancel();
    std::this_thread::sleep_for(milliseconds(25));
  }
  record.result = worker->Join();
  record.status = record.result.success ? JobStatus::succeeded : (record.result.cancelled ? JobStatus::cancelled : JobStatus::failed);
  auto report = binding;
  report["job"] = EncodeJob(record);
  if (!Call(exchange, Command::update, std::move(report), &response))
    return ERROR_PIPE_NOT_CONNECTED;
  return record.result.success ? 0 : (record.result.error ? static_cast<int>(record.result.error) : ERROR_GEN_FAILURE);
}

bool RunSessionAction(const Object& request, OwnerExchange exchange, SessionDisplay display) {
  const auto id = request.find("id"), definition = request.find("definition"), timeout = request.find("timeout_ms");
  domain::Definition action;
  if (!exchange || !display || request.size() != 3 || id == request.end() || definition == request.end() || timeout == request.end() ||
      !id->second.is<std::string>() || !contracts::IsStableId(id->second.get<std::string>()) || !definition->second.is<Object>() ||
      !domain::Definition::Load(definition->second.get<Object>(), &action) ||
      (action.kind() != domain::Kind::message && action.kind() != domain::Kind::sound) || !timeout->second.is<int64_t>() ||
      timeout->second.get<int64_t>() < 1 || timeout->second.get<int64_t>() > 30000)
    return Fail(ERROR_INVALID_DATA);
  std::atomic_bool cancelled{false}, finished{false};
  const auto until = GetTickCount64() + static_cast<uint64_t>(timeout->second.get<int64_t>());
  std::thread monitor([&] {
    while (!finished.load() && GetTickCount64() < until) {
      contracts::Response response;
      if (!Call(exchange, Command::get, {{"role", Value(std::string("session"))}, {"id", id->second}}, &response) ||
          response.body.size() != 1 || !response.body.count("cancelled") || !response.body.at("cancelled").is<bool>() ||
          response.body.at("cancelled").get<bool>())
        cancelled.store(true);
      std::this_thread::sleep_for(std::chrono::milliseconds(25));
    }
    if (!finished.load())
      cancelled.store(true);
  });
  bool success = false;
  DWORD error = ERROR_UNHANDLED_EXCEPTION;
  try {
    success = display(action, static_cast<DWORD>(timeout->second.get<int64_t>()), cancelled);
    error = success ? 0 : GetLastError();
  } catch (...) {}
  finished.store(true);
  monitor.join();
  if (cancelled.load() || GetTickCount64() >= until) {
    success = false;
    error = ERROR_CANCELLED;
  }
  contracts::Response response;
  const bool reported = Call(exchange,
                             Command::update,
                             {{"role", Value(std::string("session"))},
                              {"id", id->second},
                              {"success", Value(success)},
                              {"error", Value(static_cast<int64_t>(error))}},
                             &response);
  return success && reported;
}
}  // namespace service
}  // namespace backup
