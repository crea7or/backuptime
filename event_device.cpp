#include "stdafx.h"

#include "event_device.h"

#include <dbt.h>

DeviceEventDispatcher::DeviceEventDispatcher(const NameReader& reader) : reader_(reader) {
  if (!reader_) {
    reader_ = [](const std::wstring& path, std::wstring* name) {
      wchar_t label[MAX_PATH] = {};
      const UINT old_mode = SetErrorMode(GetErrorMode() | SEM_FAILCRITICALERRORS);
      const BOOL read = GetVolumeInformation(path.c_str(), label, MAX_PATH, nullptr, nullptr, nullptr, nullptr, 0);
      SetErrorMode(old_mode);
      if (!read) {
        return false;
      }
      *name = label;
      return true;
    };
  }
}

void DeviceEventDispatcher::Prime(DWORD drives) {
  for (unsigned int index = 0; index < 26; ++index) {
    if (drives & (DWORD(1) << index)) {
      const wchar_t letter = static_cast<wchar_t>(L'A' + index);
      const std::wstring path = std::wstring(1, letter) + L":\\";
      std::wstring name;
      if (reader_(path, &name)) {
        names_[letter] = name;
      }
    }
  }
}

std::vector<EventData> DeviceEventDispatcher::ReadNotification(UINT message, const DEV_BROADCAST_HDR* header) {
  std::vector<EventData> events;
  if ((message != DBT_DEVICEARRIVAL && message != DBT_DEVICEREMOVECOMPLETE) || !header ||
      header->dbch_size < sizeof(DEV_BROADCAST_VOLUME) || header->dbch_devicetype != DBT_DEVTYP_VOLUME) {
    return events;
  }
  const DEV_BROADCAST_VOLUME* volume = reinterpret_cast<const DEV_BROADCAST_VOLUME*>(header);
  if (volume->dbcv_unitmask & ~DWORD(0x03FFFFFF)) {
    return events;
  }
  for (unsigned int index = 0; index < 26; ++index) {
    if (!(volume->dbcv_unitmask & (DWORD(1) << index))) {
      continue;
    }
    const wchar_t letter = static_cast<wchar_t>(L'A' + index);
    EventData data;
    data.type = TYPE_EVENT_DEVICE;
    data.message = message;
    data.message_data = std::wstring(1, letter) + L":\\";
    if (message == DBT_DEVICEARRIVAL) {
      if (reader_(data.message_data, &data.message_data_name)) {
        names_[letter] = data.message_data_name;
      } else {
        names_.erase(letter);
      }
    } else {
      const auto cached = names_.find(letter);
      if (cached != names_.end()) {
        data.message_data_name = cached->second;
        names_.erase(cached);
      }
    }
    events.push_back(data);
  }
  return events;
}

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

inline DeviceState operator|(DeviceState a, DeviceState b) {
  return static_cast<DeviceState>(static_cast<uint8_t>(a) | static_cast<uint8_t>(b));
}

inline DeviceState operator&(DeviceState a, DeviceState b) {
  return static_cast<DeviceState>(static_cast<uint8_t>(a) & static_cast<uint8_t>(b));
}

inline DeviceState operator~(DeviceState a) {
  return static_cast<DeviceState>(~static_cast<uint8_t>(a));
}

EventDevice::EventDevice() : Event(TYPE_EVENT_DEVICE) {
  device_state_ = DeviceState::NO_STATE;
}

EventDevice::~EventDevice() {
}

EntryPointer EventDevice::GetNewCopy() {
  EventDevicePointer entry = new EventDevice;
  *entry = *this;
  return entry;
}

DeviceState EventDevice::GetStates() const {
  return device_state_;
}

void EventDevice::SetStates(const DeviceState stat) {
  device_state_ = stat;
}

BOOL EventDevice::GetStateFilter(const DeviceState stat) const {
  return (device_state_ & stat) != DeviceState::NO_STATE;
}

void EventDevice::SetStateFilter(const DeviceState stat, BOOL value) {
  if (value) {
    device_state_ = device_state_ | stat;
  } else {
    device_state_ = device_state_ & (~stat);
  }
}

CString EventDevice::GetDeviceName() const {
  return CString(device_name_mask_.c_str());
}

void EventDevice::SetDeviceName(const CString& name) {
  device_name_mask_ = name.GetString();
}

BOOL EventDevice::Check(const EventData& event_data, EventResult& trigger_result) {
  trigger_result.Reset();
  BOOL result = FALSE;

  if (event_data.type != TYPE_EVENT_DEVICE || event_data.message_data.size() != 3 || event_data.message_data[0] < L'A' ||
      event_data.message_data[0] > L'Z' || event_data.message_data[1] != L':' || event_data.message_data[2] != L'\\') {
    return FALSE;
  }

  // valid only for these events
  if ((event_data.message == DBT_DEVICEARRIVAL && GetStateFilter(DeviceState::CONNECTED)) ||
      (event_data.message == DBT_DEVICEREMOVECOMPLETE && GetStateFilter(DeviceState::DISCONNECTED))) {
    if (device_name_mask_.length() > 0) {
      // check drive in driveLetter
      // check the matching
      if (PathMatchSpec(event_data.message_data_name.c_str(), device_name_mask_.c_str())) {
        trigger_result.event_data = event_data.message_data;
      }
    } else {
      trigger_result.event_data = event_data.message_data;
    }
  }
  if (trigger_result.event_data.size() > 0) {
    last_activation_time_ = CompactTime();
    FillResult(trigger_result);
    result = TRUE;
  }

  return result;
}

bool EventDevice::Save(picojson::object& entry_object) {
  if (!Event::Save(entry_object)) {
    return false;
  }

  entry_object["device_name_mask"] = picojson::value(StringUtils::ToUtf8(device_name_mask_));
  entry_object["device_state"] = picojson::value((int64_t)device_state_);

  return true;
}

bool EventDevice::Load(picojson::object& entry_object) {
  if (!Event::Load(entry_object)) {
    return false;
  }

  device_name_mask_ = picojson::getWstring(entry_object, "device_name_mask", L"").c_str();
  device_state_ = (DeviceState)picojson::getInt64(entry_object, "device_state", 0);

  return true;
}
