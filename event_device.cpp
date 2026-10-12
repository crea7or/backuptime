#include "stdafx.h"

#include "event_device.h"

#include <dbt.h>

#include "event_device_dialog.h"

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

std::vector<EVENT_DATA> DeviceEventDispatcher::ReadNotification(UINT message, const DEV_BROADCAST_HDR* header) {
  std::vector<EVENT_DATA> events;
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
    EVENT_DATA data;
    data.type = TYPE_EVENT_DEVICE;
    data.message = message;
    data.messageData = std::wstring(1, letter) + L":\\";
    if (message == DBT_DEVICEARRIVAL) {
      if (reader_(data.messageData, &data.messageDataName)) {
        names_[letter] = data.messageDataName;
      } else {
        names_.erase(letter);
      }
    } else {
      const auto cached = names_.find(letter);
      if (cached != names_.end()) {
        data.messageDataName = cached->second;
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

inline DEVICE_STATE operator|(DEVICE_STATE a, DEVICE_STATE b) {
  return static_cast<DEVICE_STATE>(static_cast<uint8_t>(a) | static_cast<uint8_t>(b));
}

inline DEVICE_STATE operator&(DEVICE_STATE a, DEVICE_STATE b) {
  return static_cast<DEVICE_STATE>(static_cast<uint8_t>(a) & static_cast<uint8_t>(b));
}

inline DEVICE_STATE operator~(DEVICE_STATE a) {
  return static_cast<DEVICE_STATE>(~static_cast<uint8_t>(a));
}

EventDevice::EventDevice() : Event(TYPE_EVENT_DEVICE) {
  deviceState = DEVICE_STATE::NO_STATE;
}

EventDevice::~EventDevice() {
}

LPENTRY EventDevice::GetNewCopy() {
  LPEVENTDEVICE entryPtr = new EventDevice;
  *entryPtr = *this;
  return entryPtr;
}

int EventDevice::GetImage() {
  return ICON_EVENT_DEVICE;
}

DEVICE_STATE EventDevice::GetStates() const {
  return deviceState;
}

void EventDevice::SetStates(const DEVICE_STATE stat) {
  deviceState = stat;
}

BOOL EventDevice::GetStateFilter(const DEVICE_STATE stat) const {
  return (deviceState & stat) != DEVICE_STATE::NO_STATE;
}

void EventDevice::SetStateFilter(const DEVICE_STATE stat, BOOL value) {
  if (value) {
    deviceState = deviceState | stat;
  } else {
    deviceState = deviceState & (~stat);
  }
}

CString EventDevice::GetDeviceName() const {
  return CString(deviceNameMask.c_str());
}

void EventDevice::SetDeviceName(const CString& name) {
  deviceNameMask = name.GetString();
}

BOOL EventDevice::Check(const EVENT_DATA& eventData, EVENT_RESULT& triggerResult) {
  triggerResult.Reset();
  BOOL result = FALSE;

  if (eventData.type != TYPE_EVENT_DEVICE || eventData.messageData.size() != 3 || eventData.messageData[0] < L'A' ||
      eventData.messageData[0] > L'Z' || eventData.messageData[1] != L':' || eventData.messageData[2] != L'\\') {
    return FALSE;
  }

  // valid only for these events
  if ((eventData.message == DBT_DEVICEARRIVAL && GetStateFilter(DEVICE_STATE::CONNECTED)) ||
      (eventData.message == DBT_DEVICEREMOVECOMPLETE && GetStateFilter(DEVICE_STATE::DISCONNECTED))) {
    if (deviceNameMask.length() > 0) {
      // check drive in driveLetter
      // check the matching
      if (PathMatchSpec(eventData.messageDataName.c_str(), deviceNameMask.c_str())) {
        triggerResult.eventData = eventData.messageData;
      }
    } else {
      triggerResult.eventData = eventData.messageData;
    }
  }
  if (triggerResult.eventData.size() > 0) {
    lastActivationTime = CompactTime();
    FillResult(triggerResult);
    result = TRUE;
  }

  return result;
}

BOOL EventDevice::GetListDispInfo(LVITEM* listItemPtr) {
  BOOL result = FALSE;
  result = Event::GetListDispInfo(listItemPtr);
  if (listItemPtr->mask & LVIF_IMAGE) {
    listItemPtr->iImage = GetImage();
  }
  return result;
}

BOOL EventDevice::Edit(DWORD) {
  BOOL result = FALSE;
  EventDeviceDialog l_mfcDiaog(this);
  if (l_mfcDiaog.DoModal() == IDOK) {
    result = TRUE;
  }
  return result;
}

bool EventDevice::Save(picojson::object& entryObject) {
  if (!Event::Save(entryObject)) {
    return false;
  }

  entryObject["device_name_mask"] = picojson::value(StringUtils::ToUtf8(deviceNameMask));
  entryObject["device_state"] = picojson::value((int64_t)deviceState);

  return true;
}

bool EventDevice::Load(picojson::object& entryObject) {
  if (!Event::Load(entryObject)) {
    return false;
  }

  deviceNameMask = picojson::getWstring(entryObject, "device_name_mask", L"").c_str();
  deviceState = (DEVICE_STATE)picojson::getInt64(entryObject, "device_state", 0);

  return true;
}
