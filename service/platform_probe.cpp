#include "stdafx.h"

#include "platform_probe.h"

#include <cfgmgr32.h>
#include <taskschd.h>
#include <winioctl.h>

namespace backup {
namespace service {
namespace {
DWORD CALLBACK IgnoreDeviceEvent(HCMNOTIFICATION, PVOID, CM_NOTIFY_ACTION, PCM_NOTIFY_EVENT_DATA, DWORD) {
  return ERROR_SUCCESS;
}
}  // namespace

PlatformProbe ProbePlatform() {
  PlatformProbe result;
  const auto manager = OpenSCManager(nullptr, nullptr, SC_MANAGER_CONNECT);
  if (manager) {
    if (!CloseServiceHandle(manager))
      result.scm_error = GetLastError();
  } else {
    result.scm_error = GetLastError();
  }

  const auto initialized = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
  if (SUCCEEDED(initialized)) {
    ITaskService* scheduler = nullptr;
    auto status =
        CoCreateInstance(CLSID_TaskScheduler, nullptr, CLSCTX_INPROC_SERVER, IID_ITaskService, reinterpret_cast<void**>(&scheduler));
    if (SUCCEEDED(status)) {
      VARIANT empty;
      VariantInit(&empty);
      status = scheduler->Connect(empty, empty, empty, empty);
      scheduler->Release();
    }
    result.task_scheduler_hresult = status;
    CoUninitialize();
  } else {
    result.task_scheduler_hresult = initialized;
  }
  CM_NOTIFY_FILTER filter = {};
  filter.cbSize = sizeof(filter);
  filter.FilterType = CM_NOTIFY_FILTER_TYPE_DEVICEINTERFACE;
  filter.u.DeviceInterface.ClassGuid = GUID_DEVINTERFACE_VOLUME;
  HCMNOTIFICATION notification = nullptr;
  result.device_configret = CM_Register_Notification(&filter, nullptr, IgnoreDeviceEvent, &notification);
  if (result.device_configret == CR_SUCCESS)
    result.device_configret = CM_Unregister_Notification(notification);
  return result;
}

bool ServiceLifecycle::BeginStart() {
  if (state_ != ServiceState::stopped)
    return false;
  state_ = ServiceState::start_pending;
  return true;
}

bool ServiceLifecycle::Started() {
  if (state_ != ServiceState::start_pending)
    return false;
  state_ = ServiceState::running;
  return true;
}

bool ServiceLifecycle::RequestStop() {
  if (state_ == ServiceState::stopped)
    return false;
  state_ = ServiceState::stop_pending;
  return true;
}

bool ServiceLifecycle::FinishStop(bool workers_joined, bool state_flushed) {
  if (state_ != ServiceState::stop_pending || !workers_joined || !state_flushed)
    return false;
  state_ = ServiceState::stopped;
  return true;
}
}  // namespace service
}  // namespace backup
