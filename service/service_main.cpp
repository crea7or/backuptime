#include "stdafx.h"

#include <cfgmgr32.h>
#include <objbase.h>
#include <winioctl.h>

#include <stdexcept>

#include "deployment_state.h"
#include "migration_files.h"
#include "scm_host.h"
#include "windows_host.h"

namespace backup {
namespace service {
namespace {
class Devices {
 public:

  explicit Devices(DeviceProvider& provider) : provider_(provider) {
  }

  ~Devices() {
    if (!Stop())
      RaiseFailFastException(nullptr, nullptr, 0);
  }

  bool Start() {
    mask_ = GetLogicalDrives();
    if (!mask_)
      return false;
    provider_.Prime(mask_);
    CM_NOTIFY_FILTER filter = {};
    filter.cbSize = sizeof(filter);
    filter.FilterType = CM_NOTIFY_FILTER_TYPE_DEVICEINTERFACE;
    filter.u.DeviceInterface.ClassGuid = GUID_DEVINTERFACE_VOLUME;
    const auto result = CM_Register_Notification(&filter, this, Callback, &notification_);
    if (result != CR_SUCCESS) {
      SetLastError(CM_MapCrToWin32Err(result, ERROR_GEN_FAILURE));
      return false;
    }
    return true;
  }

  bool Poll() {
    // Drive-letter assignment can follow the interface notification. Also scan
    // at a bounded interval so arrival/removal is not lost during mounting.
    if (!dirty_.exchange(false) && GetTickCount64() - sampled_ < 250)
      return true;
    sampled_ = GetTickCount64();
    const DWORD current = GetLogicalDrives();
    if (!current)
      return false;
    const DWORD removed = mask_ & ~current, added = current & ~mask_;
    if (removed) {
      if (!provider_.Post(false, removed))
        return false;
      mask_ &= ~removed;
    }
    if (added) {
      if (!provider_.Post(true, added))
        return false;
      mask_ |= added;
    }
    return true;
  }

  bool Stop() {
    if (!notification_)
      return true;
    const auto result = CM_Unregister_Notification(notification_);
    if (result != CR_SUCCESS) {
      SetLastError(CM_MapCrToWin32Err(result, ERROR_GEN_FAILURE));
      return false;
    }
    notification_ = nullptr;
    return true;
  }

 private:

  static DWORD CALLBACK Callback(HCMNOTIFICATION, PVOID context, CM_NOTIFY_ACTION, PCM_NOTIFY_EVENT_DATA, DWORD) {
    static_cast<Devices*>(context)->dirty_.store(true);
    return ERROR_SUCCESS;
  }

  DeviceProvider& provider_;
  HCMNOTIFICATION notification_ = nullptr;
  std::atomic_bool dirty_{true};
  DWORD mask_ = 0;
  uint64_t sampled_ = 0;
};

class NativeHost {
 public:

  explicit NativeHost(ServiceLoop& loop) : loop_(loop), devices_(provider_) {
  }

  bool Start() {
    if (!ReadHostConfig(&config_, &pins_) || !ValidateControlPaths(config_) || !GrantClientQuery())
      return false;
    execution_owner_ = ExecutionOwner::Acquire(config_.root);
    ProtectedPaths deployment_pins;
    if (!execution_owner_ || !VerifyDeployment(config_, &deployment_pins))
      return false;
    platform_ = std::make_unique<WindowsOwnerPlatform>(config_);
    broker_ = std::make_unique<OwnerBroker>(*platform_, config_.worker, config_.power_grants);
    store_ = std::make_unique<CoordinatorStore>(config_.root);
    coordinator_ = std::make_unique<Coordinator>(*store_, *broker_, clock_, provider_);
    dispatcher_ = std::make_unique<IpcDispatcher>(*coordinator_);
    dispatcher_->SetJobProgress([&](const std::string& job) {
      return broker_->Progress(job);
    });
    dispatcher_->SetOwnerStatus([&](const std::string& owner) {
      if (!config_.tasks.count(owner))
        return picojson::object{
            {"ready", picojson::value(false)}, {"error", picojson::value(int64_t{ERROR_NOT_FOUND})}, {"checked", picojson::value(true)}};
      return broker_->OwnerStatus(owner);
    });
    PipeOptions owner;
    owner.name = kOwnerPipe;
    owner.broker_sid = config_.service_sid;
    owner.client_sid = "S-1-5-11";
    owner.connections = 8;
    owner.pin_peers = true;
    DWORD error = 0;
    if (!owners_.Start(owner, &error)) {
      SetLastError(error);
      return false;
    }
    broker_->SetDrain([&] {
      DrainOwners();
    });
    broker_->SetPowerAdmission([&](const std::string& job, size_t index) {
      if (loop_.StopRequested()) {
        SetLastError(ERROR_CANCELLED);
        return false;
      }
      const bool admitted = coordinator_->AdmitPower(job, index);
      if (loop_.StopRequested()) {
        SetLastError(ERROR_CANCELLED);
        return false;
      }
      return admitted;
    });
    if (!coordinator_->Start() || !GrantLeaseOwners(config_, store_->lease_path()) || !devices_.Start())
      return false;
    for (const auto& enrollment : config_.tasks) {
      if (loop_.StopRequested())
        return true;
      broker_->Ready(enrollment.first);
    }
    refresh_ = config_.tasks.begin();
    PipeOptions ui;
    ui.name = kPublicPipe;
    ui.broker_sid = config_.service_sid;
    ui.client_sid = "S-1-5-11";
    if (!public_.Start(ui, &error)) {
      SetLastError(error);
      return false;
    }
    return true;
  }

  void DrainOwners() {
    if (broker_)
      owners_.Poll(
          [&](const PipePeer& peer, const std::string& bytes) {
            return broker_->Handle(peer, bytes);
          },
          8);
  }

  bool Tick() {
    if (GetTickCount64() - refreshed_ >= 500 && !config_.tasks.empty()) {
      if (refresh_ == config_.tasks.end())
        refresh_ = config_.tasks.begin();
      broker_->Ready(refresh_->first);
      ++refresh_;
      refreshed_ = GetTickCount64();
    }
    DrainOwners();
    public_.Poll(*dispatcher_, 4);
    if (loop_.StopRequested())
      return true;
    devices_.Poll();
    coordinator_->Pump();
    return coordinator_->running();
  }

  void Reject() {
    public_.Stop();
    if (!devices_.Stop())
      throw std::runtime_error("device callback unregister failed");
  }

  bool Stop() {
    bool result = devices_.Stop();
    try {
      if (coordinator_)
        result = coordinator_->Stop() && result;
    } catch (...) {
      result = false;
    }
    coordinator_.reset();
    dispatcher_.reset();
    owners_.Stop();
    broker_.reset();
    platform_.reset();
    store_.reset();
    // SCM may report STOPPED as soon as this hook returns. Release binary pins
    // and finally the execution gate here, after all executors/store handles.
    pins_ = ProtectedPaths();
    execution_owner_.reset();
    return result;
  }

 private:

  std::map<std::string, std::wstring>::const_iterator refresh_;
  uint64_t refreshed_ = 0;
  ServiceLoop& loop_;
  HostConfig config_;
  ProtectedPaths pins_;
  std::unique_ptr<ExecutionOwner> execution_owner_;
  WindowsClock clock_;
  DeviceProvider provider_;
  Devices devices_;
  std::unique_ptr<WindowsOwnerPlatform> platform_;
  std::unique_ptr<OwnerBroker> broker_;
  std::unique_ptr<CoordinatorStore> store_;
  std::unique_ptr<Coordinator> coordinator_;
  std::unique_ptr<IpcDispatcher> dispatcher_;
  PipeServer owners_, public_;
};

SERVICE_STATUS_HANDLE status_handle = nullptr;
std::shared_ptr<ServiceLoop> active;

DWORD WINAPI Handler(DWORD control, DWORD, LPVOID, LPVOID) {
  if (control == SERVICE_CONTROL_STOP || control == SERVICE_CONTROL_SHUTDOWN) {
    if (auto loop = std::atomic_load(&active))
      loop->RequestStop();
    return NO_ERROR;
  }
  return control == SERVICE_CONTROL_INTERROGATE ? NO_ERROR : ERROR_CALL_NOT_IMPLEMENTED;
}

void WINAPI ServiceMain(DWORD, LPWSTR*) {
  status_handle = RegisterServiceCtrlHandlerExW(kServiceName, Handler, nullptr);
  if (!status_handle)
    return;
  auto loop = std::make_shared<ServiceLoop>([](const HostStatus& value) {
    SERVICE_STATUS status = {};
    status.dwServiceType = SERVICE_WIN32_OWN_PROCESS;
    switch (value.state) {
      case ServiceState::start_pending:
        status.dwCurrentState = SERVICE_START_PENDING;
        break;
      case ServiceState::running:
        status.dwCurrentState = SERVICE_RUNNING;
        status.dwControlsAccepted = SERVICE_ACCEPT_STOP | SERVICE_ACCEPT_SHUTDOWN;
        break;
      case ServiceState::stop_pending:
        status.dwCurrentState = SERVICE_STOP_PENDING;
        break;
      default:
        status.dwCurrentState = SERVICE_STOPPED;
        break;
    }
    status.dwCheckPoint = value.checkpoint;
    status.dwWaitHint = value.wait_hint;
    status.dwWin32ExitCode = value.error;
    if (!SetServiceStatus(status_handle, &status) && value.state != ServiceState::stopped) {
      if (auto running = std::atomic_load(&active))
        running->RequestStop();
    }
  });
  std::atomic_store(&active, loop);
  const HRESULT com = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
  const HRESULT security =
      SUCCEEDED(com)
          ? CoInitializeSecurity(
                nullptr, -1, nullptr, nullptr, RPC_C_AUTHN_LEVEL_PKT_PRIVACY, RPC_C_IMP_LEVEL_IMPERSONATE, nullptr, EOAC_NONE, nullptr)
          : com;
  NativeHost host(*loop);
  HostActions actions{[&] {
                        return SUCCEEDED(security) && host.Start();
                      },
                      [&] {
                        return host.Tick();
                      },
                      [&] {
                        return host.Stop();
                      },
                      [&] {
                        host.Reject();
                      }};
  loop->Run(actions);
  if (!loop->CleanStop())
    RaiseFailFastException(nullptr, nullptr, 0);
  std::atomic_store(&active, std::shared_ptr<ServiceLoop>());
  if (SUCCEEDED(com))
    CoUninitialize();
}
}  // namespace

int RunScm() {
  if (!SetDefaultDllDirectories(LOAD_LIBRARY_SEARCH_APPLICATION_DIR | LOAD_LIBRARY_SEARCH_SYSTEM32))
    return static_cast<int>(GetLastError());
  SERVICE_TABLE_ENTRYW table[] = {{const_cast<LPWSTR>(kServiceName), ServiceMain}, {nullptr, nullptr}};
  if (!StartServiceCtrlDispatcherW(table))
    return static_cast<int>(GetLastError());
  return 0;
}
}  // namespace service
}  // namespace backup

int WINAPI wWinMain(HINSTANCE, HINSTANCE, LPWSTR, int) {
  return backup::service::RunScm();
}
