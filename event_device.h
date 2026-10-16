#pragma once

#include <dbt.h>

#include <functional>
#include <map>

#include "event.h"

// UI-owned label cache. Removal notifications never query a departed volume.
class DeviceEventDispatcher {
 public:

  using NameReader = std::function<bool(const std::wstring&, std::wstring*)>;
  explicit DeviceEventDispatcher(const NameReader& reader = NameReader());
  void Prime(DWORD drives);
  std::vector<EventData> ReadNotification(UINT message, const DEV_BROADCAST_HDR* header);

 private:

  NameReader reader_;
  std::map<wchar_t, std::wstring> names_;
};

enum class DeviceState : uint8_t {
  NO_STATE = 0,
  CONNECTED = 1 << 0,
  DISCONNECTED = 1 << 1,
};

// handle WM_DEVICECHANGE message
class EventDevice : public Event {
 public:

  EventDevice();
  ~EventDevice() override;

  EntryPointer GetNewCopy() override;

  BOOL GetListDispInfo(LVITEM* list_item) override;
  int GetImage() override;

  BOOL Check(const EventData& event_data, EventResult& trigger_result) override;
  BOOL Edit(DWORD = 0) override;

  DeviceState GetStates() const;
  void SetStates(const DeviceState stat);
  BOOL GetStateFilter(const DeviceState stat) const;
  void SetStateFilter(const DeviceState stat, BOOL value);

  bool Save(picojson::object& entry_object) override;
  bool Load(picojson::object& entry_object) override;

  CString GetDeviceName() const;
  void SetDeviceName(const CString& name);

 protected:

  std::wstring device_name_mask_;
  DeviceState device_state_;
};

using EventDevicePointer = EventDevice*;
