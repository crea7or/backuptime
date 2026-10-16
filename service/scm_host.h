#pragma once

#include <atomic>
#include <functional>

#include "platform_probe.h"

namespace backup {
namespace service {
struct HostStatus {
  ServiceState state = ServiceState::stopped;
  DWORD checkpoint = 0, wait_hint = 0, error = 0;
};

struct HostActions {
  std::function<bool()> start, tick, stop;
  std::function<void()> reject;
};

// Control callbacks only signal RequestStop. A heartbeat maintains pending
// checkpoints while owner recovery, cancellation/join or durable flush blocks.
class ServiceLoop {
 public:

  explicit ServiceLoop(std::function<void(const HostStatus&)> report);

  void RequestStop() {
    stop_.store(true);
  }

  bool StopRequested() const {
    return stop_.load();
  }

  DWORD Run(const HostActions& actions);

  bool CleanStop() const {
    return clean_.load();
  }

 private:

  std::atomic_bool stop_{false}, clean_{false};
  std::function<void(const HostStatus&)> report_;
};
}  // namespace service
}  // namespace backup
