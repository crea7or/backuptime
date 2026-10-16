#include "stdafx.h"

#include "coordinator_events.h"

#include <Shlwapi.h>

#include <utility>

#include "../picojson_utils.h"

namespace backup {
namespace service {
namespace {
bool Calendar(int64_t minute, SYSTEMTIME* time) {
  if (!ValidMinute(minute))
    return false;
  const uint64_t ticks = uint64_t(minute) * 600000000 + 116444736000000000;
  FILETIME file{static_cast<DWORD>(ticks), static_cast<DWORD>(ticks >> 32)};
  return FileTimeToSystemTime(&file, time) != FALSE;
}

bool ReadLabel(const std::wstring& path, std::wstring* name) {
  DWORD previous = 0;
  if (!SetThreadErrorMode(SEM_FAILCRITICALERRORS, &previous))
    return false;
  wchar_t label[MAX_PATH] = {};
  const bool read = GetVolumeInformationW(path.c_str(), label, MAX_PATH, nullptr, nullptr, nullptr, nullptr, 0) != FALSE;
  SetThreadErrorMode(previous, nullptr);
  if (read)
    *name = label;
  return read;
}
}  // namespace

int64_t WindowsClock::Minute() {
  FILETIME now;
  GetSystemTimeAsFileTime(&now);
  const uint64_t ticks = (uint64_t(now.dwHighDateTime) << 32) | now.dwLowDateTime;
  if (ticks < 116444736000000000)
    return -1;
  return static_cast<int64_t>((ticks - 116444736000000000) / 600000000);
}

DeviceProvider::DeviceProvider(LabelReader reader) : reader_(reader ? std::move(reader) : ReadLabel) {
}

bool DeviceProvider::Post(bool arrival, DWORD drives) {
  if (!drives || (drives & ~DWORD{0x03ffffff}))
    return false;
  std::lock_guard<std::mutex> lock(mutex_);
  if (queue_.size() >= 256)
    return false;
  queue_.push_back({arrival, drives});
  return true;
}

void DeviceProvider::Prime(DWORD drives) {
  for (unsigned i = 0; i < 26; ++i)
    if (drives & (DWORD{1} << i)) {
      const wchar_t letter = static_cast<wchar_t>(L'A' + i);
      std::wstring name;
      if (reader_(std::wstring(1, letter) + L":\\", &name))
        labels_[letter] = std::move(name);
    }
}

bool DeviceProvider::Peek(std::vector<DeviceSignal>* signals) {
  if (!signals)
    return false;
  if (prepared_.empty()) {
    Notification notification;
    {
      std::lock_guard<std::mutex> lock(mutex_);
      if (queue_.empty())
        return false;
      notification = queue_.front();
    }
    // Do not publish a partial mask/cache if a host label reader throws while
    // preparing a later volume. The original notification remains retryable.
    auto labels = labels_;
    std::vector<DeviceSignal> prepared;
    for (unsigned i = 0; i < 26; ++i) {
      if (!(notification.drives & (DWORD{1} << i)))
        continue;
      const wchar_t letter = static_cast<wchar_t>(L'A' + i);
      DeviceSignal signal{notification.arrival, std::wstring(1, letter) + L":\\", L""};
      if (notification.arrival) {
        if (reader_(signal.path, &signal.label))
          labels[letter] = signal.label;
        else
          labels.erase(letter);
      } else {
        const auto found = labels.find(letter);
        if (found != labels.end()) {
          signal.label = found->second;
          labels.erase(found);
        }
      }
      prepared.push_back(std::move(signal));
    }
    labels_ = std::move(labels);
    prepared_ = std::move(prepared);
  }
  *signals = prepared_;
  return true;
}

void DeviceProvider::Acknowledge() {
  std::lock_guard<std::mutex> lock(mutex_);
  if (!queue_.empty())
    queue_.pop_front();
  prepared_.clear();
}

bool TimeMatches(const domain::Definition& event, int64_t minute) {
  if (event.kind() != domain::Kind::time_event)
    return false;
  const auto& fields = event.fields();
  const auto activation = picojson::getInt64(fields, "event_activation_time", -1);
  const auto period = picojson::getInt64(fields, "periodicity_selected", 0);
  const auto value = picojson::getInt64(fields, "periodicity_value", 0);
  SYSTEMTIME now = {}, origin = {};
  if (minute < activation || !Calendar(minute, &now) || !Calendar(activation, &origin) || period < 0 || period > 5 || (period && !value) ||
      ((period == 1 || period == 2) && value != 1))
    return false;
  const auto days = picojson::getInt64(fields, "week_days_filter", 0);
  if (days && !(days & (int64_t{1} << now.wDayOfWeek)))
    return false;
  if (!period)
    return minute == activation;
  if (period >= 3) {
    const uint64_t interval = uint64_t(value) * (period == 3 ? 1440 : (period == 4 ? 60 : 1));
    return interval && uint64_t(minute - activation) % interval == 0;
  }
  return now.wMinute == origin.wMinute && now.wHour == origin.wHour && now.wDay == origin.wDay &&
         (period == 2 || now.wMonth == origin.wMonth);
}

bool DeviceMatches(const domain::Definition& event, const DeviceSignal& signal) {
  if (event.kind() != domain::Kind::device_event)
    return false;
  const auto state = picojson::getInt64(event.fields(), "device_state", 0);
  if (!(state & (signal.arrival ? 1 : 2)))
    return false;
  const auto mask = engine::Text(event.fields(), "device_name_mask");
  return mask.empty() || PathMatchSpecW(signal.label.c_str(), mask.c_str()) != FALSE;
}
}  // namespace service
}  // namespace backup
