#pragma once

#include <cstdint>

namespace backup {
namespace service {
struct PlatformProbe {
  std::uint32_t scm_error = 0;
  std::int32_t task_scheduler_hresult = 0;
  std::uint32_t device_configret = 0;
};

// Read-only feasibility probe: no account/service/task changes or credentials.
PlatformProbe ProbePlatform();

enum class ServiceState { stopped, start_pending, running, stop_pending };

// Coordinator-owned state, not a replacement for SCM callbacks (phase 6).
class ServiceLifecycle {
 public:

  ServiceState state() const {
    return state_;
  }

  bool CanAdmit() const {
    return state_ == ServiceState::running;
  }

  bool BeginStart();
  bool Started();
  bool RequestStop();
  bool FinishStop(bool workers_joined, bool state_flushed);

 private:

  ServiceState state_ = ServiceState::stopped;
};
}  // namespace service
}  // namespace backup
