#include "stdafx.h"

#include "scm_host.h"

#include <chrono>
#include <mutex>
#include <thread>

namespace backup {
namespace service {
ServiceLoop::ServiceLoop(std::function<void(const HostStatus&)> report) : report_(std::move(report)) {
}

DWORD ServiceLoop::Run(const HostActions& actions) {
  if (!report_ || !actions.start || !actions.tick || !actions.reject || !actions.stop)
    return ERROR_INVALID_PARAMETER;
  ServiceLifecycle lifecycle;
  std::mutex mutex;
  std::atomic_bool complete{false};
  HostStatus status;
  auto publish = [&](ServiceState state, DWORD error = 0) {
    std::lock_guard<std::mutex> lock(mutex);
    if (state == ServiceState::running && stop_.load())
      state = ServiceState::stop_pending;
    const bool pending = state == ServiceState::start_pending || state == ServiceState::stop_pending;
    const DWORD checkpoint = pending ? (status.state == state ? (status.checkpoint < MAXDWORD ? status.checkpoint + 1 : MAXDWORD) : 1) : 0;
    status.state = state;
    status.error = error;
    status.checkpoint = checkpoint;
    status.wait_hint = status.checkpoint ? 5000 : 0;
    report_(status);
  };
  lifecycle.BeginStart();
  publish(ServiceState::start_pending);
  std::thread heartbeat([&] {
    auto previous = GetTickCount64();
    while (!complete.load()) {
      {
        std::lock_guard<std::mutex> lock(mutex);
        if (stop_.load() && status.state != ServiceState::stop_pending && status.state != ServiceState::stopped) {
          status.state = ServiceState::stop_pending;
          status.checkpoint = 1;
          status.wait_hint = 5000;
          report_(status);
        } else if (GetTickCount64() - previous >= 1000 &&
                   (status.state == ServiceState::start_pending || status.state == ServiceState::stop_pending)) {
          ++status.checkpoint;
          report_(status);
          previous = GetTickCount64();
        }
      }
      std::this_thread::sleep_for(std::chrono::milliseconds(25));
    }
  });
  DWORD error = ERROR_SUCCESS;
  try {
    SetLastError(ERROR_SUCCESS);
    if (stop_.load()) {
    } else if (!actions.start())
      error = GetLastError() ? GetLastError() : ERROR_SERVICE_NOT_ACTIVE;
    else if (!stop_.load()) {
      lifecycle.Started();
      publish(ServiceState::running);
      while (!stop_.load()) {
        if (!actions.tick()) {
          error = GetLastError() ? GetLastError() : ERROR_GEN_FAILURE;
          break;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
      }
    }
  } catch (...) {
    error = ERROR_UNHANDLED_EXCEPTION;
  }
  stop_.store(true);
  lifecycle.RequestStop();
  publish(ServiceState::stop_pending, error);
  bool clean = false;
  try {
    actions.reject();
  } catch (...) {
    if (!error)
      error = ERROR_UNHANDLED_EXCEPTION;
  }
  try {
    clean = actions.stop();
  } catch (...) {
    if (!error)
      error = ERROR_UNHANDLED_EXCEPTION;
  }
  if (!clean && !error)
    error = ERROR_WRITE_FAULT;
  lifecycle.FinishStop(clean, clean);
  clean_.store(clean);
  complete.store(true);
  heartbeat.join();
  publish(clean ? ServiceState::stopped : ServiceState::stop_pending, error);
  return error;
}
}  // namespace service
}  // namespace backup
