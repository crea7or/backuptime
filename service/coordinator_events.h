#pragma once

#include <deque>
#include <functional>
#include <map>
#include <mutex>

#include "coordinator_state.h"

namespace backup {
namespace service {

class Clock {
 public:

  virtual ~Clock() = default;
  virtual int64_t Minute() = 0;
};

class WindowsClock : public Clock {
 public:

  int64_t Minute() override;
};

struct DeviceSignal {
  bool arrival = true;
  std::wstring path, label;
};

// Notification callbacks enqueue only; label reads and matching run on the
// coordinator thread. Peek retains ownership until the durable commit is acked.
class DeviceProvider {
 public:

  using LabelReader = std::function<bool(const std::wstring&, std::wstring*)>;
  explicit DeviceProvider(LabelReader reader = {});
  bool Post(bool arrival, DWORD drives);
  void Prime(DWORD drives);
  bool Peek(std::vector<DeviceSignal>* signals);
  void Acknowledge();

 private:

  struct Notification {
    bool arrival;
    DWORD drives;
  };

  LabelReader reader_;
  std::mutex mutex_;
  std::deque<Notification> queue_;
  std::map<wchar_t, std::wstring> labels_;
  std::vector<DeviceSignal> prepared_;
};

bool TimeMatches(const domain::Definition& event, int64_t minute);
bool DeviceMatches(const domain::Definition& event, const DeviceSignal& signal);

}  // namespace service
}  // namespace backup
