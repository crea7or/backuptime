#include "stdafx.h"

#include <powrprof.h>
#include <sddl.h>
#include <taskschd.h>
#include <wtsapi32.h>

#include <chrono>
#include <stdexcept>
#include <thread>

#include "windows_host.h"
#include "windows_identity.h"

namespace backup {
namespace service {
namespace {
template <typename T>
class Com {
 public:

  ~Com() {
    if (value_)
      value_->Release();
  }

  T** put() {
    return &value_;
  }

  T* operator->() const {
    return value_;
  }

 private:

  T* value_ = nullptr;
};

class Bstr {
 public:

  explicit Bstr(const std::wstring& value = {}) : value_(SysAllocStringLen(value.data(), static_cast<UINT>(value.size()))) {
  }

  ~Bstr() {
    SysFreeString(value_);
  }

  BSTR* put() {
    SysFreeString(value_);
    value_ = nullptr;
    return &value_;
  }

  BSTR get() const {
    return value_;
  }

  std::wstring str() const {
    return value_ ? std::wstring(value_, SysStringLen(value_)) : std::wstring();
  }

 private:

  BSTR value_;
};

void Require(HRESULT result) {
  if (FAILED(result)) {
    SetLastError(static_cast<DWORD>(result));
    throw std::runtime_error("task scheduler");
  }
}

class NativeRun : public TaskRun {
 public:

  explicit NativeRun(IRunningTask* task) : task_(task) {
  }

  ~NativeRun() override {
    task_->Release();
  }

  bool Finished() override {
    TASK_STATE state = TASK_STATE_UNKNOWN;
    Require(task_->get_State(&state));
    if (state == TASK_STATE_UNKNOWN)
      throw std::runtime_error("unknown task lifetime");
    return state != TASK_STATE_RUNNING && state != TASK_STATE_QUEUED;
  }

  void Stop() override {
    Require(task_->Stop());
  }

 private:

  IRunningTask* task_;
};

class ShutdownPrivilege {
 public:

  ShutdownPrivilege() {
    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY | TOKEN_ADJUST_PRIVILEGES, &token_))
      return;
    TOKEN_PRIVILEGES desired = {};
    desired.PrivilegeCount = 1;
    desired.Privileges[0].Attributes = SE_PRIVILEGE_ENABLED;
    if (!LookupPrivilegeValueW(nullptr, SE_SHUTDOWN_NAME, &desired.Privileges[0].Luid))
      return;
    DWORD size = sizeof(previous_);
    SetLastError(ERROR_SUCCESS);
    ready_ = AdjustTokenPrivileges(token_, FALSE, &desired, sizeof(previous_), &previous_, &size) && GetLastError() == ERROR_SUCCESS;
  }

  ~ShutdownPrivilege() {
    if (token_) {
      if (ready_)
        AdjustTokenPrivileges(token_, FALSE, &previous_, 0, nullptr, nullptr);
      CloseHandle(token_);
    }
  }

  bool ready() const {
    return ready_;
  }

 private:

  HANDLE token_ = nullptr;
  TOKEN_PRIVILEGES previous_ = {};
  bool ready_ = false;
};
}  // namespace

struct WindowsOwnerPlatform::Impl {
  explicit Impl(HostConfig value) : config(std::move(value)) {
    Require(
        CoCreateInstance(CLSID_TaskScheduler, nullptr, CLSCTX_INPROC_SERVER, IID_ITaskService, reinterpret_cast<void**>(scheduler.put())));
    VARIANT empty;
    VariantInit(&empty);
    Require(scheduler->Connect(empty, empty, empty, empty));
  }

  IRegisteredTask* Task(const std::string& owner) {
    const auto found = config.tasks.find(owner);
    if (found == config.tasks.end())
      throw std::runtime_error("owner not enrolled");
    Com<ITaskFolder> root;
    Bstr folder(L"\\");
    Require(scheduler->GetFolder(folder.get(), root.put()));
    IRegisteredTask* task = nullptr;
    Bstr name(found->second);
    Require(root->GetTask(name.get(), &task));
    return task;
  }

  HostConfig config;
  Com<ITaskService> scheduler;
};

WindowsOwnerPlatform::WindowsOwnerPlatform(HostConfig config) : impl_(std::make_unique<Impl>(std::move(config))) {
}

WindowsOwnerPlatform::~WindowsOwnerPlatform() = default;

bool WindowsOwnerPlatform::Inspect(const std::string& owner, TaskFacts* output) {
  if (!output || !impl_->config.tasks.count(owner))
    return false;
  Com<IRegisteredTask> task;
  *task.put() = impl_->Task(owner);
  Com<ITaskDefinition> definition;
  Require(task->get_Definition(definition.put()));
  Com<IPrincipal> principal;
  Require(definition->get_Principal(principal.put()));
  Bstr user, group;
  Require(principal->get_UserId(user.put()));
  Require(principal->get_GroupId(group.put()));
  TASK_RUNLEVEL_TYPE level = TASK_RUNLEVEL_HIGHEST;
  TASK_LOGON_TYPE logon = TASK_LOGON_NONE;
  Require(principal->get_RunLevel(&level));
  Require(principal->get_LogonType(&logon));
  TaskFacts facts;
  facts.owner_sid = AccountSid(user.str());
  if (!contracts::IsOwnerSid(Utf8(user.str())))
    facts.display_name = Utf8(user.str());
  facts.least_privilege = level == TASK_RUNLEVEL_LUA && group.str().empty();
  if (logon == TASK_LOGON_PASSWORD)
    facts.logon = contracts::LogonMode::password;
  else if (logon == TASK_LOGON_S4U)
    facts.logon = contracts::LogonMode::s4u;
  else if (logon == TASK_LOGON_INTERACTIVE_TOKEN)
    facts.logon = contracts::LogonMode::interactive;
  else
    return false;
  VARIANT_BOOL enabled = VARIANT_FALSE;
  Require(task->get_Enabled(&enabled));
  facts.enabled = enabled != VARIANT_FALSE;
  Com<ITaskSettings> settings;
  Require(definition->get_Settings(settings.put()));
  VARIANT_BOOL demand = VARIANT_FALSE, on_battery = VARIANT_TRUE, stop_battery = VARIANT_TRUE, idle = VARIANT_TRUE, network = VARIANT_TRUE;
  Require(settings->get_AllowDemandStart(&demand));
  Require(settings->get_DisallowStartIfOnBatteries(&on_battery));
  Require(settings->get_StopIfGoingOnBatteries(&stop_battery));
  Require(settings->get_RunOnlyIfIdle(&idle));
  Require(settings->get_RunOnlyIfNetworkAvailable(&network));
  TASK_INSTANCES_POLICY multiple = TASK_INSTANCES_IGNORE_NEW;
  Require(settings->get_MultipleInstances(&multiple));
  Bstr limit;
  Require(settings->get_ExecutionTimeLimit(limit.put()));
  facts.demand = demand != VARIANT_FALSE;
  facts.parallel = multiple == TASK_INSTANCES_PARALLEL;
  facts.conditions_clear = !on_battery && !stop_battery && !idle && !network;
  facts.unlimited = limit.str() == L"PT0S";
  Com<ITriggerCollection> triggers;
  Require(definition->get_Triggers(triggers.put()));
  LONG count = 0;
  Require(triggers->get_Count(&count));
  if (count < 0)
    return false;
  facts.triggers = static_cast<size_t>(count);
  Com<IActionCollection> actions;
  Require(definition->get_Actions(actions.put()));
  Require(actions->get_Count(&count));
  if (count < 0)
    return false;
  facts.actions = static_cast<size_t>(count);
  if (count == 1) {
    Com<IAction> action;
    Require(actions->get_Item(1, action.put()));
    TASK_ACTION_TYPE type = TASK_ACTION_COM_HANDLER;
    Require(action->get_Type(&type));
    if (type != TASK_ACTION_EXEC)
      return false;
    Com<IExecAction> exec;
    Require(action->QueryInterface(IID_IExecAction, reinterpret_cast<void**>(exec.put())));
    Bstr path, arguments, directory;
    Require(exec->get_Path(path.put()));
    Require(exec->get_Arguments(arguments.put()));
    Require(exec->get_WorkingDirectory(directory.put()));
    facts.executable = path.str();
    facts.arguments = arguments.str();
    facts.directory = directory.str();
  }
  Bstr sddl;
  Require(task->GetSecurityDescriptor(OWNER_SECURITY_INFORMATION | DACL_SECURITY_INFORMATION, sddl.put()));
  PSECURITY_DESCRIPTOR descriptor = nullptr;
  if (!ConvertStringSecurityDescriptorToSecurityDescriptorW(sddl.get(), SDDL_REVISION_1, &descriptor, nullptr))
    return false;
  facts.protected_task = TrustedDescriptor(descriptor, false, {"S-1-5-18", "S-1-5-32-544"});
  LocalFree(descriptor);
  if (facts.logon == contracts::LogonMode::interactive) {
    PWTS_SESSION_INFOW sessions = nullptr;
    DWORD size = 0;
    if (WTSEnumerateSessionsW(WTS_CURRENT_SERVER_HANDLE, 0, 1, &sessions, &size)) {
      for (DWORD index = 0; index < size; ++index)
        if (sessions[index].State == WTSActive && ActiveSession(owner, sessions[index].SessionId))
          facts.signed_in = true;
      WTSFreeMemory(sessions);
    }
  }
  *output = std::move(facts);
  return true;
}

std::unique_ptr<TaskRun> WindowsOwnerPlatform::Launch(const std::string& owner, const std::string& ticket) {
  TaskFacts facts;
  if (!IsCapability(ticket) || !Inspect(owner, &facts) || !ValidTask(facts, owner, impl_->config.worker))
    return {};
  Com<IRegisteredTask> task;
  *task.put() = impl_->Task(owner);
  VARIANT parameter;
  VariantInit(&parameter);
  parameter.vt = VT_BSTR;
  parameter.bstrVal = SysAllocString(Wide(ticket).c_str());
  IRunningTask* running = nullptr;
  const HRESULT status = task->RunEx(parameter, 0, 0, nullptr, &running);
  VariantClear(&parameter);
  Require(status);
  if (!running)
    return {};
  return std::make_unique<NativeRun>(running);
}

bool WindowsOwnerPlatform::Quiesce(const std::string& owner) {
  TaskFacts facts;
  if (!Inspect(owner, &facts) || !ValidTask(facts, owner, impl_->config.worker))
    return false;
  Com<IRegisteredTask> task;
  *task.put() = impl_->Task(owner);
  Require(task->Stop(0));
  const auto until = GetTickCount64() + 15000;
  while (GetTickCount64() < until) {
    Com<IRunningTaskCollection> instances;
    Require(task->GetInstances(0, instances.put()));
    LONG count = -1;
    Require(instances->get_Count(&count));
    if (!count)
      return true;
    std::this_thread::sleep_for(std::chrono::milliseconds(25));
  }
  SetLastError(ERROR_TIMEOUT);
  return false;
}

bool WindowsOwnerPlatform::Verify(const PipePeer& peer, PeerRole role, const std::string& owner) {
  if (!peer.process || peer.process_id != GetProcessId(peer.process.get()) || peer.caller.sid != owner ||
      peer.caller.elevated_administrator || owner == impl_->config.broker_sid || WaitForSingleObject(peer.process.get(), 0) != WAIT_TIMEOUT)
    return false;
  HANDLE raw = nullptr;
  if (!OpenProcessToken(peer.process.get(), TOKEN_QUERY, &raw))
    return false;
  std::shared_ptr<void> token(raw, CloseHandle);
  contracts::CallerIdentity primary;
  DWORD error = 0, session = 0, size = 0;
  if (!ReadTokenIdentity(raw, &primary, &error) || primary.sid != owner || primary.elevated_administrator ||
      !GetTokenInformation(raw, TokenSessionId, &session, sizeof(session), &size) || session != peer.session_id)
    return false;
  wchar_t image[32768] = {};
  DWORD length = static_cast<DWORD>(std::size(image));
  if (!QueryFullProcessImageNameW(peer.process.get(), 0, image, &length))
    return false;
  const auto& expected = role == PeerRole::worker ? impl_->config.worker : impl_->config.session;
  HANDLE expected_file =
      CreateFileW(expected.c_str(), FILE_READ_ATTRIBUTES, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
  if (expected_file == INVALID_HANDLE_VALUE)
    return false;
  std::shared_ptr<void> file(expected_file, CloseHandle);
  wchar_t installed[32768] = {};
  const DWORD installed_length =
      GetFinalPathNameByHandleW(expected_file, installed, static_cast<DWORD>(std::size(installed)), VOLUME_NAME_NT);
  length = static_cast<DWORD>(std::size(image));
  return installed_length && installed_length < std::size(installed) &&
         QueryFullProcessImageNameW(peer.process.get(), PROCESS_NAME_NATIVE, image, &length) && _wcsicmp(image, installed) == 0 &&
         (role == PeerRole::worker || ActiveSession(owner, session));
}

bool WindowsOwnerPlatform::Power(const domain::Definition& action) {
  if (action.kind() != domain::Kind::power) {
    SetLastError(ERROR_ACCESS_DENIED);
    return false;
  }
  ShutdownPrivilege privilege;
  if (!privilege.ready()) {
    SetLastError(ERROR_PRIVILEGE_NOT_HELD);
    return false;
  }
  const auto& fields = action.fields();
  const auto hibernate = fields.find("hibernate");
  const auto force = fields.find("force");
  const auto operation = fields.find("operation");
  const bool forced = force != fields.end() && force->second.is<bool>() && force->second.get<bool>();
  if (hibernate != fields.end() && hibernate->second.is<bool>() && hibernate->second.get<bool>())
    return SetSuspendState(TRUE, forced, FALSE) != FALSE;
  const auto flags = operation == fields.end() || !operation->second.is<int64_t>() ? int64_t{0} : operation->second.get<int64_t>();
  if (flags != EWX_SHUTDOWN && flags != EWX_REBOOT && flags != EWX_POWEROFF) {
    SetLastError(ERROR_ACCESS_DENIED);
    return false;
  }
  return InitiateSystemShutdownExW(
             nullptr, nullptr, 0, forced, flags == EWX_REBOOT, SHTDN_REASON_MAJOR_APPLICATION | SHTDN_REASON_FLAG_PLANNED) != FALSE;
}
}  // namespace service
}  // namespace backup
