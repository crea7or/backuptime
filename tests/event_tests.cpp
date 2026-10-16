#include "stdafx.h"

#include "event_tests.h"

#include <algorithm>
#include <iostream>
#include <iterator>
#include <limits>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include "events_container.h"

namespace {
const char* event_name = "registry";
size_t scenarios = 0;

void Require(bool condition, const char* message) {
  if (!condition)
    throw std::runtime_error(std::string("event test [") + event_name + "]: " + message);
}

void Scenario() {
  ++scenarios;
}

CompactTime Calendar(WORD year, WORD month, WORD day, WORD hour = 0, WORD minute = 0) {
  SYSTEMTIME calendar = {};
  calendar.wYear = year;
  calendar.wMonth = month;
  calendar.wDay = day;
  calendar.wHour = hour;
  calendar.wMinute = minute;
  FILETIME time;
  Require(SystemTimeToFileTime(&calendar, &time) && FileTimeToSystemTime(&time, &calendar), "calendar fixture invalid");
  return CompactTime(calendar);
}

CompactTime Shift(const CompactTime& time, uint64_t minutes) {
  CompactTime shifted(0);
  Require(shifted.SetFromMinutes(time.GetInMinutes() + minutes), "shifted calendar fixture invalid");
  return shifted;
}

std::string Saved(Entry* entry) {
  picojson::object object;
  Require(entry->Save(object), "configuration save");
  return picojson::value(object).serialize();
}

void CheckConfiguredModel(Event* event, EntryType type) {
  Require(event && event->GetType() == type && std::wstring(event->GetAlias()) == L"event \u0416 \u4f60\u597d" &&
              std::wstring(event->GetInfo()) == L"info\r\n\u0414\u0430\u043d\u043d\u044b\u0435" &&
              std::wstring(event->GetDescription()) == L"description \u4f60\u597d" && event->IsActive() && event->IsReadOnly() &&
              event->GetLastActivationTime() == Calendar(2040, 6, 1, 23, 59),
          "configured common fields/activation differ from independent expectations");
  if (auto* timer = dynamic_cast<EventTime*>(event))
    Require(timer->GetActivationTime() == Calendar(2040, 5, 30, 23, 59) && timer->GetWeekDays() == WeekDays::FRIDAY &&
                timer->GetPeriodicity() == Periodicity::HOURS && timer->GetPeriodicityValue() == 7,
            "configured timer calendar/weekday/interval");
  if (auto* device = dynamic_cast<EventDevice*>(event))
    Require(device->GetDeviceName() == L"backup \u0416*" && device->GetStateFilter(DeviceState::CONNECTED) &&
                device->GetStateFilter(DeviceState::DISCONNECTED),
            "configured device name/states");
}

void CheckModel(EntryType type, int image) {
  Scenario();
  EventsContainer factory;
  std::unique_ptr<Entry> entry(factory.GetNew(type));
  auto* event = dynamic_cast<Event*>(entry.get());
  Require(event && event->GetType() == type && *event->GetItemName(), "factory identity/localized name");
  event->SetAlias(L"event \u0416 \u4f60\u597d");
  event->SetInfo(L"info\r\n\u0414\u0430\u043d\u043d\u044b\u0435");
  event->SetDescription(L"description \u4f60\u597d");
  event->SetActive(TRUE);
  event->SetReadOnly(TRUE);
  event->SetListItem(42);
  event->SetLastActivationTime(Calendar(2040, 6, 1, 23, 59));
  if (auto* timer = dynamic_cast<EventTime*>(event)) {
    timer->SetActivationTime(Calendar(2040, 5, 30, 23, 59));
    timer->SetWeekDays(WeekDays::FRIDAY);
    Require(timer->ConfigurePeriodicity(TRUE, Periodicity::HOURS, 7), "time model configuration");
  }
  if (auto* device = dynamic_cast<EventDevice*>(event)) {
    device->SetDeviceName(L"backup \u0416*");
    device->SetStateFilter(DeviceState::CONNECTED, TRUE);
    device->SetStateFilter(DeviceState::DISCONNECTED, TRUE);
  }
  // Setting the activation calendar also formats the timer description.
  event->SetDescription(L"description \u4f60\u597d");
  const std::string before = Saved(event);
  std::unique_ptr<Entry> clone(event->GetNewCopy());
  auto* cloned_event = dynamic_cast<Event*>(clone.get());
  Require(cloned_event && clone.get() != event && clone->GetType() == type && clone->GetListItem() == -1 && Saved(clone.get()) == before &&
              cloned_event->GetLastActivationTime() == event->GetLastActivationTime(),
          "clone lost configuration/activation or retained UI observer");
  CheckConfiguredModel(cloned_event, type);
  clone->SetAlias(L"changed clone");
  cloned_event->SetLastActivationTime(Calendar(2041, 1, 1));
  if (auto* timer = dynamic_cast<EventTime*>(clone.get())) {
    timer->SetActivationTime(Calendar(2042, 1, 1));
    timer->SetWeekDays(WeekDays::SUNDAY);
    timer->ConfigurePeriodicity(FALSE, Periodicity::MINUTES, 0);
  }
  if (auto* device = dynamic_cast<EventDevice*>(clone.get())) {
    device->SetDeviceName(L"changed mask");
    device->SetStates(DeviceState::NO_STATE);
  }
  Require(Saved(event) == before, "clone modification changed original");
  picojson::object object;
  Require(event->Save(object), "model save");
  std::unique_ptr<Entry> loaded(factory.GetNew(type));
  Require(loaded->Load(object) && Saved(loaded.get()) == before, "Unicode/settings/activation JSON round trip");
  CheckConfiguredModel(dynamic_cast<Event*>(loaded.get()), type);
  object["active"] = picojson::value(std::string("invalid boolean"));
  Require(!loaded->Load(object) && Saved(loaded.get()) == before, "malformed base field loaded or mutated configuration");
  LVITEM item = {};
  item.mask = LVIF_TEXT | LVIF_IMAGE;
  event->GetListDispInfo(&item);
  Require(item.pszText && std::wstring(item.pszText) == event->GetAlias() && item.iImage == image && event->GetImage() == image,
          "list alias/image mapping");
  item.iSubItem = 1;
  event->GetListDispInfo(&item);
  Require(item.pszText && std::wstring(item.pszText) == event->GetDescription(), "list description mapping");
}

void CheckTime(EventTime& event, const CompactTime& time, bool expected) {
  Scenario();
  EventData input;
  input.type = TYPE_EVENT_TIME;
  input.time = time;
  EventResult result;
  const CompactTime previous = event.GetLastActivationTime();
  Require((event.Check(input, result) != FALSE) == expected, "time decision differs from expected boundary");
  if (expected) {
    Require(result.type == TYPE_EVENT_TIME && result.time == time && result.event_name == event.GetAlias() && result.event_data.empty() &&
                event.GetLastActivationTime() == time,
            "successful time event lost result/activation");
  } else {
    Require(event.GetLastActivationTime() == previous, "unmatched time changed activation");
  }
}

void TestTime() {
  const CompactTime start = Calendar(2028, 2, 28, 23, 59);
  EventTime once;
  once.SetActivationTime(start);
  CheckTime(once, Calendar(2028, 2, 28, 23, 58), false);
  CheckTime(once, start, true);
  CheckTime(once, start, false);
  CheckTime(once, Shift(start, 1), false);
  Scenario();
  picojson::object fired;
  once.Save(fired);
  EventTime restored_once;
  Require(restored_once.Load(fired), "fired one-shot load");
  CheckTime(restored_once, start, false);
  Scenario();
  EventTime seconds;
  seconds.SetActivationTime(start.GetInMinutes() * 60 + 59);
  Require(seconds.GetActivationTime() == start, "seconds setter did not truncate to minutes");
  CheckTime(seconds, start, true);

  struct Repeat {
    Periodicity type;
    uint32_t value;
    uint64_t minutes;
  };

  const Repeat repeats[] = {{Periodicity::MINUTES, 7, 7}, {Periodicity::HOURS, 3, 180}, {Periodicity::DAYS, 2, 2880}};
  for (const auto& repeat : repeats) {
    EventTime timer;
    timer.SetActivationTime(start);
    Require(timer.ConfigurePeriodicity(TRUE, repeat.type, repeat.value), "repeat setup");
    CheckTime(timer, Calendar(2028, 2, 28, 23, 58), false);
    CheckTime(timer, start, true);
    CheckTime(timer, start, false);
    CheckTime(timer, Shift(start, repeat.minutes - 1), false);
    CheckTime(timer, Shift(start, repeat.minutes), true);
    CheckTime(timer, Shift(start, repeat.minutes), false);
    CheckTime(timer, Shift(start, repeat.minutes + 1), false);
    CheckTime(timer, Shift(start, repeat.minutes * 4), true);
    timer.SetPeriodicityValue(MAXDWORD);
    CheckTime(timer, Shift(start, repeat.minutes * 5), false);
  }

  EventTime monthly;
  monthly.SetActivationTime(Calendar(2028, 1, 31, 13, 15));
  monthly.ConfigurePeriodicity(TRUE, Periodicity::MONTHS, 1);
  CheckTime(monthly, Calendar(2027, 12, 31, 13, 15), false);
  CheckTime(monthly, Calendar(2028, 1, 31, 13, 15), true);
  CheckTime(monthly, Calendar(2028, 2, 29, 13, 15), false);
  CheckTime(monthly, Calendar(2028, 3, 31, 13, 14), false);
  CheckTime(monthly, Calendar(2028, 3, 31, 14, 15), false);
  CheckTime(monthly, Calendar(2028, 3, 31, 13, 15), true);
  CheckTime(monthly, Calendar(2028, 3, 31, 13, 15), false);
  CheckTime(monthly, Calendar(2029, 1, 31, 13, 15), true);

  EventTime yearly;
  yearly.SetActivationTime(Calendar(2028, 2, 29, 23, 59));
  yearly.ConfigurePeriodicity(TRUE, Periodicity::YEARS, 1);
  CheckTime(yearly, Calendar(2024, 2, 29, 23, 59), false);
  CheckTime(yearly, Calendar(2028, 2, 29, 23, 59), true);
  CheckTime(yearly, Calendar(2029, 2, 28, 23, 59), false);
  CheckTime(yearly, Calendar(2032, 3, 29, 23, 59), false);
  CheckTime(yearly, Calendar(2032, 2, 29, 23, 58), false);
  CheckTime(yearly, Calendar(2032, 2, 29, 22, 59), false);
  CheckTime(yearly, Calendar(2032, 2, 29, 23, 59), true);
  CheckTime(yearly, Calendar(2032, 2, 29, 23, 59), false);

  // The fixture is a Sunday; derive every following weekday through real date conversion.
  const CompactTime sunday = Calendar(2026, 10, 11, 12, 0);
  Require(sunday.GetDayOfWeek() == 0, "weekday fixture");
  for (unsigned int selected = 0; selected < 7; ++selected) {
    EventTime weekly;
    weekly.SetActivationTime(sunday);
    weekly.ConfigurePeriodicity(TRUE, Periodicity::DAYS, 1);
    const auto day = static_cast<WeekDays>(1U << selected);
    weekly.SetWeekDaysFilter(day, TRUE);
    Require(weekly.GetWeekDaysFilter(day) && weekly.GetWeekDays() == day, "enable weekday bit");
    for (unsigned int current = 0; current < 7; ++current)
      CheckTime(weekly, Shift(sunday, uint64_t(current) * 1440), current == selected);
    weekly.SetWeekDaysFilter(day, FALSE);
    Require(!weekly.GetWeekDaysFilter(day) && weekly.GetWeekDays() == WeekDays::NO_WEEK_FILTER, "disable weekday bit");
    CheckTime(weekly, Shift(sunday, 7 * 1440), true);
  }

  EventTime filtered_once;
  filtered_once.SetActivationTime(sunday);
  filtered_once.SetWeekDays(WeekDays::MONDAY);
  CheckTime(filtered_once, sunday, false);
  filtered_once.SetWeekDays(WeekDays::NO_WEEK_FILTER);
  CheckTime(filtered_once, sunday, true);

  EventTime combined;
  combined.SetActivationTime(sunday);
  combined.ConfigurePeriodicity(TRUE, Periodicity::DAYS, 1);
  combined.SetWeekDaysFilter(WeekDays::MONDAY, TRUE);
  combined.SetWeekDaysFilter(WeekDays::FRIDAY, TRUE);
  CheckTime(combined, Shift(sunday, 1440), true);
  CheckTime(combined, Shift(sunday, 5 * 1440), true);
  combined.SetWeekDaysFilter(WeekDays::MONDAY, FALSE);
  Require(combined.GetWeekDays() == WeekDays::FRIDAY, "clearing weekday bit removed other selections");
  CheckTime(combined, Shift(sunday, 8 * 1440), false);
  CheckTime(combined, Shift(sunday, 12 * 1440), true);

  EventTime invalid;
  invalid.SetActivationTime(start);
  CheckTime(invalid, CompactTime(0), false);
  invalid.SetActivationTime(CompactTime(0));
  CheckTime(invalid, start, false);
  invalid.SetActivationTime(start);
  invalid.SetSelectedPeriodicity(static_cast<Periodicity>(255));
  CheckTime(invalid, start, false);
  for (const auto period : {Periodicity::YEARS, Periodicity::MONTHS, Periodicity::DAYS, Periodicity::HOURS, Periodicity::MINUTES}) {
    invalid.SetSelectedPeriodicity(period);
    invalid.SetPeriodicityValue(0);
    CheckTime(invalid, start, false);
    if (period == Periodicity::MONTHS || period == Periodicity::YEARS) {
      invalid.SetPeriodicityValue(2);
      CheckTime(invalid, start, false);
    }
  }

  EventTime configured;
  for (const auto period : {Periodicity::YEARS, Periodicity::MONTHS, Periodicity::DAYS, Periodicity::HOURS, Periodicity::MINUTES}) {
    Scenario();
    Require(configured.ConfigurePeriodicity(TRUE, period, 65000) && configured.GetPeriodicity() == period &&
                configured.GetPeriodicityValue() == ((period == Periodicity::YEARS || period == Periodicity::MONTHS) ? 1U : 65000U),
            "repeat configuration upper bound/normalization");
  }
  for (const auto value : {uint32_t(0), uint32_t(65001), uint32_t(MAXDWORD)}) {
    Scenario();
    const auto before = Saved(&configured);
    Require(!configured.ConfigurePeriodicity(TRUE, Periodicity::MINUTES, value) && Saved(&configured) == before,
            "invalid interval accepted or changed settings");
  }
  for (const auto period : {Periodicity::NO_PERIODICITY, static_cast<Periodicity>(255)}) {
    Scenario();
    const auto before = Saved(&configured);
    Require(!configured.ConfigurePeriodicity(TRUE, period, 1) && Saved(&configured) == before, "invalid repeat mode changed settings");
  }
  Scenario();
  Require(configured.ConfigurePeriodicity(FALSE, Periodicity::MINUTES, 0) && configured.GetPeriodicity() == Periodicity::NO_PERIODICITY &&
              configured.GetPeriodicityValue() == 1,
          "disabled repetition retained old repeat");

  configured.SetActivationTime(start);
  configured.ConfigurePeriodicity(TRUE, Periodicity::HOURS, 3);
  const auto before = Saved(&configured);
  picojson::object valid;
  configured.Save(valid);

  struct InvalidField {
    const char* key;
    int64_t value;
  };

  const InvalidField bad_fields[] = {{"event_activation_time", -1},
                                     {"event_activation_time", (std::numeric_limits<int64_t>::max)()},
                                     {"week_days_filter", -1},
                                     {"week_days_filter", 128},
                                     {"periodicity_selected", -1},
                                     {"periodicity_selected", 256},
                                     {"periodicity_value", -1},
                                     {"periodicity_value", 0},
                                     {"periodicity_value", int64_t(MAXDWORD) + 1}};
  for (const auto& field : bad_fields) {
    Scenario();
    auto malformed = valid;
    malformed[field.key] = picojson::value(field.value);
    Require(!configured.Load(malformed) && Saved(&configured) == before, "malformed time field loaded or mutated settings");
  }
  for (const auto period : {Periodicity::YEARS, Periodicity::MONTHS}) {
    Scenario();
    auto malformed = valid;
    malformed["periodicity_selected"] = picojson::value(static_cast<int64_t>(period));
    malformed["periodicity_value"] = picojson::value(int64_t(2));
    Require(!configured.Load(malformed) && Saved(&configured) == before, "unsupported calendar multiplier loaded");
  }
}

EventData DeviceInput(UINT message, const std::wstring& drive = L"E:\\", const std::wstring& name = L"backup volume") {
  EventData input;
  input.type = TYPE_EVENT_DEVICE;
  input.message = message;
  input.message_data = drive;
  input.message_data_name = name;
  return input;
}

void CheckDevice(EventDevice& device, const EventData& input, bool expected) {
  Scenario();
  EventResult result;
  result.type = TYPE_EVENT_TIME;
  result.event_data = L"stale drive";
  result.event_name = L"stale name";
  const auto previous = device.GetLastActivationTime();
  Require((device.Check(input, result) != FALSE) == expected, "device decision differs from expected filter/context");
  if (expected) {
    Require(result.type == TYPE_EVENT_DEVICE && result.event_data == input.message_data && result.event_name == device.GetAlias() &&
                result.time.IsValid() && result.time == device.GetLastActivationTime(),
            "device result/activation/context incorrect");
  } else {
    Require(
        result.type == TYPE_NULL && result.event_name.empty() && result.event_data.empty() && device.GetLastActivationTime() == previous,
        "unmatched device retained stale result or changed activation");
  }
}

void TestDevice() {
  EventDevice device;
  Require(device.GetStates() == DeviceState::NO_STATE && device.GetDeviceName().IsEmpty(), "default device filters");
  CheckDevice(device, DeviceInput(DBT_DEVICEARRIVAL), false);
  CheckDevice(device, DeviceInput(DBT_DEVICEREMOVECOMPLETE), false);
  device.SetStateFilter(DeviceState::CONNECTED, TRUE);
  Require(device.GetStateFilter(DeviceState::CONNECTED) && !device.GetStateFilter(DeviceState::DISCONNECTED), "connect filter bit");
  CheckDevice(device, DeviceInput(DBT_DEVICEARRIVAL), true);
  CheckDevice(device, DeviceInput(DBT_DEVICEARRIVAL), true);  // Separate arrivals may occur within one minute.
  CheckDevice(device, DeviceInput(DBT_DEVICEREMOVECOMPLETE), false);
  device.SetStateFilter(DeviceState::DISCONNECTED, TRUE);
  device.SetStateFilter(DeviceState::CONNECTED, FALSE);
  Require(!device.GetStateFilter(DeviceState::CONNECTED) && device.GetStateFilter(DeviceState::DISCONNECTED), "disconnect filter bit");
  CheckDevice(device, DeviceInput(DBT_DEVICEARRIVAL), false);
  CheckDevice(device, DeviceInput(DBT_DEVICEREMOVECOMPLETE), true);
  device.SetStateFilter(DeviceState::CONNECTED, TRUE);
  device.SetDeviceName(L"BACKUP*");
  CheckDevice(device, DeviceInput(DBT_DEVICEARRIVAL), true);
  CheckDevice(device, DeviceInput(DBT_DEVICEREMOVECOMPLETE), true);
  CheckDevice(device, DeviceInput(DBT_DEVICEARRIVAL, L"E:\\", L"other volume"), false);
  CheckDevice(device, DeviceInput(DBT_DEVICEREMOVECOMPLETE, L"E:\\", L""), false);
  device.SetDeviceName(L"\u0416 backup ?");
  CheckDevice(device, DeviceInput(DBT_DEVICEARRIVAL, L"Z:\\", L"\u0416 backup 1"), true);
  CheckDevice(device, DeviceInput(DBT_DEVICEARRIVAL, L"Z:\\", L"\u0416 backup 12"), false);
  device.SetDeviceName(L"");
  CheckDevice(device, DeviceInput(DBT_DEVICEREMOVECOMPLETE, L"A:\\", L""), true);
  CheckDevice(device, DeviceInput(DBT_DEVICEREMOVECOMPLETE, L"Z:\\", L""), true);
  for (const auto* invalid : {L"", L"e:\\", L"E:", L"E:/", L"..\\", L"E:\\file", L"[ :\\", L"\\\\server\\share"})
    CheckDevice(device, DeviceInput(DBT_DEVICEARRIVAL, invalid), false);
  auto wrong_type = DeviceInput(DBT_DEVICEARRIVAL);
  wrong_type.type = TYPE_EVENT_TIME;
  CheckDevice(device, wrong_type, false);
  for (const auto message : {UINT(0), UINT(DBT_DEVICEQUERYREMOVE), UINT(DBT_DEVNODES_CHANGED)})
    CheckDevice(device, DeviceInput(message), false);
  device.SetStates(DeviceState::NO_STATE);
  CheckDevice(device, DeviceInput(DBT_DEVICEARRIVAL), false);
  CheckDevice(device, DeviceInput(DBT_DEVICEREMOVECOMPLETE), false);
}

void TestDispatcher() {
  event_name = "device dispatcher";
  std::vector<std::wstring> reads;
  std::wstring label = L"startup \u0416";
  bool readable = true;
  DeviceEventDispatcher dispatcher([&](const std::wstring& path, std::wstring* name) {
    reads.push_back(path);
    if (!readable)
      return false;
    *name = label;
    return true;
  });
  DEV_BROADCAST_VOLUME volume = {};
  volume.dbcv_size = sizeof(volume);
  volume.dbcv_devicetype = DBT_DEVTYP_VOLUME;
  volume.dbcv_unitmask = (DWORD(1) << 0) | (DWORD(1) << 25);
  const auto* header = reinterpret_cast<const DEV_BROADCAST_HDR*>(&volume);
  Scenario();
  dispatcher.Prime(volume.dbcv_unitmask);
  Require(reads == std::vector<std::wstring>({L"A:\\", L"Z:\\"}), "prime missed drive-mask endpoints");
  auto removed = dispatcher.ReadNotification(DBT_DEVICEREMOVECOMPLETE, header);
  Require(removed.size() == 2 && removed[0].message_data == L"A:\\" && removed[1].message_data == L"Z:\\" &&
              removed[0].message_data_name == label && removed[1].message_data_name == label && reads.size() == 2,
          "removal lost primed label or queried departed drive");
  Scenario();
  removed = dispatcher.ReadNotification(DBT_DEVICEREMOVECOMPLETE, header);
  Require(removed.size() == 2 && removed[0].message_data_name.empty() && removed[1].message_data_name.empty() && reads.size() == 2,
          "consumed removal labels retained or queried");

  Scenario();
  volume.dbcv_unitmask = 0x03FFFFFF;
  label = L"arrival \u4f60\u597d";
  const auto arrived = dispatcher.ReadNotification(DBT_DEVICEARRIVAL, header);
  Require(arrived.size() == 26 && reads.size() == 28, "arrival mask lost a drive");
  for (size_t index = 0; index < arrived.size(); ++index) {
    const auto path = std::wstring(1, static_cast<wchar_t>(L'A' + index)) + L":\\";
    Require(arrived[index].type == TYPE_EVENT_DEVICE && arrived[index].message == DBT_DEVICEARRIVAL &&
                arrived[index].message_data == path && arrived[index].message_data_name == label && reads[index + 2] == path,
            "arrival type/message/ordering/label");
  }
  removed = dispatcher.ReadNotification(DBT_DEVICEREMOVECOMPLETE, header);
  Require(removed.size() == 26 && reads.size() == 28, "removal mask lost a drive or read labels");
  for (const auto& input : removed)
    Require(input.type == TYPE_EVENT_DEVICE && input.message == DBT_DEVICEREMOVECOMPLETE && input.message_data_name == label,
            "removal type/message/cached label");

  volume.dbcv_unitmask = DWORD(1) << 4;
  Scenario();
  label = L"old label";
  dispatcher.ReadNotification(DBT_DEVICEARRIVAL, header);
  label = L"new label";
  dispatcher.ReadNotification(DBT_DEVICEARRIVAL, header);
  removed = dispatcher.ReadNotification(DBT_DEVICEREMOVECOMPLETE, header);
  Require(removed.size() == 1 && removed[0].message_data_name == label, "repeat arrival did not replace cached label");
  Scenario();
  dispatcher.ReadNotification(DBT_DEVICEARRIVAL, header);
  readable = false;
  auto failed = dispatcher.ReadNotification(DBT_DEVICEARRIVAL, header);
  const size_t after_failure = reads.size();
  removed = dispatcher.ReadNotification(DBT_DEVICEREMOVECOMPLETE, header);
  Require(failed.size() == 1 && failed[0].message_data_name.empty() && removed.size() == 1 && removed[0].message_data_name.empty() &&
              reads.size() == after_failure,
          "unreadable arrival retained previous device label");
  Scenario();
  dispatcher.Prime(volume.dbcv_unitmask);
  const auto after_prime = reads.size();
  removed = dispatcher.ReadNotification(DBT_DEVICEREMOVECOMPLETE, header);
  Require(removed.size() == 1 && removed[0].message_data_name.empty() && reads.size() == after_prime, "failed prime fabricated label");

  readable = true;
  label = L"retained through invalid notifications";
  dispatcher.Prime(volume.dbcv_unitmask);

  const auto expect_ignored = [&](UINT message, const DEV_BROADCAST_HDR* input) {
    Scenario();
    const size_t before = reads.size();
    Require(dispatcher.ReadNotification(message, input).empty() && reads.size() == before, "invalid notification accepted or read label");
  };
  expect_ignored(DBT_DEVICEARRIVAL, nullptr);
  expect_ignored(DBT_DEVICEREMOVECOMPLETE, nullptr);
  for (const auto message : {UINT(0), UINT(DBT_DEVICEQUERYREMOVE), UINT(DBT_DEVNODES_CHANGED)})
    expect_ignored(message, header);
  for (const auto size : {DWORD(0), static_cast<DWORD>(sizeof(DEV_BROADCAST_HDR)), static_cast<DWORD>(sizeof(volume) - 1)}) {
    volume.dbcv_size = size;
    expect_ignored(DBT_DEVICEARRIVAL, header);
    expect_ignored(DBT_DEVICEREMOVECOMPLETE, header);
  }
  volume.dbcv_size = sizeof(volume);
  volume.dbcv_devicetype = DBT_DEVTYP_HANDLE;
  expect_ignored(DBT_DEVICEARRIVAL, header);
  volume.dbcv_devicetype = DBT_DEVTYP_VOLUME;
  for (const auto mask : {DWORD(0), DWORD(1) << 26, (DWORD(1) << 31) | (DWORD(1) << 4)}) {
    volume.dbcv_unitmask = mask;
    expect_ignored(DBT_DEVICEARRIVAL, header);
    expect_ignored(DBT_DEVICEREMOVECOMPLETE, header);
  }
  Scenario();
  volume.dbcv_unitmask = DWORD(1) << 4;
  const auto before_removal = reads.size();
  removed = dispatcher.ReadNotification(DBT_DEVICEREMOVECOMPLETE, header);
  Require(removed.size() == 1 && removed[0].message_data_name == label && reads.size() == before_removal,
          "rejected notifications changed cached labels");
}

void TestSystem() {
  EventSystem system;
  Scenario();
  Require(system.IsReadOnly() && system.GetEvent() == 0 && !system.Edit(), "system placeholder defaults/edit contract");
  system.SetEvent(WM_ENDSESSION);
  system.SetLastActivationTime(Calendar(2040, 6, 1));
  system.SetListItem(7);
  std::unique_ptr<Entry> clone(system.GetNewCopy());
  auto* copied = dynamic_cast<EventSystem*>(clone.get());
  Require(copied && copied->GetEvent() == WM_ENDSESSION && copied->GetListItem() == -1, "system selector clone");
  copied->SetEvent(WM_QUERYENDSESSION);
  Require(system.GetEvent() == WM_ENDSESSION, "system selector clone changed original");
  for (const auto message : {UINT(0), UINT(WM_ENDSESSION), UINT(WM_QUERYENDSESSION), UINT(DBT_DEVICEARRIVAL)}) {
    Scenario();
    EventData input;
    input.type = TYPE_EVENT_SYSTEM;
    input.message = message;
    input.time = Calendar(2041, 1, 1);
    EventResult result;
    Require(!system.Check(input, result) && system.GetLastActivationTime() == Calendar(2040, 6, 1),
            "unsupported system event triggered or changed activation");
  }
}

void TestContainer() {
  event_name = "container";
  Scenario();
  EventData input;
  Require(input.type == TYPE_NULL && input.message == 0 && input.message_data.empty() && input.message_data_name.empty(), "input defaults");
  EventResult result;
  result.type = TYPE_EVENT_DEVICE;
  result.event_data = L"stale drive";
  result.event_name = L"stale name";
  result.Reset();
  Require(result.type == TYPE_NULL && result.event_data.empty() && result.event_name.empty() && result.time.IsValid(), "result reset");
  EventsContainer events;
  Event* matched = nullptr;
  CompactTime previous(0);
  Require(!events.Check(input, result, &matched, &previous) && !matched && previous.IsEmpty(), "empty container matched");

  events.AddEntry(new EventSystem);
  auto device = std::make_unique<EventDevice>();
  device->SetStateFilter(DeviceState::CONNECTED, TRUE);
  device->SetAlias(L"device");
  auto* device_ptr = device.get();
  events.AddEntry(device.release());
  const auto start = Calendar(2040, 6, 1, 12, 30);
  const auto old = Calendar(2039, 6, 1, 12, 30);
  auto first = std::make_unique<EventTime>();
  first->SetActivationTime(start);
  first->SetLastActivationTime(old);
  first->SetAlias(L"first timer");
  auto* first_ptr = first.get();
  events.AddEntry(first.release());
  auto second = std::make_unique<EventTime>();
  second->SetActivationTime(start);
  second->SetLastActivationTime(old);
  second->SetAlias(L"second timer");
  auto* second_ptr = second.get();
  events.AddEntry(second.release());

  Scenario();
  Require(events.Check(DeviceInput(DBT_DEVICEARRIVAL), result, &matched) && matched == device_ptr && result.event_data == L"E:\\" &&
              first_ptr->GetLastActivationTime() == old && second_ptr->GetLastActivationTime() == old,
          "device dispatch crossed event types");
  Scenario();
  input.type = TYPE_EVENT_TIME;
  input.time = start;
  Require(events.Check(input, result, &matched, &previous) && matched == first_ptr && previous == old && result.time == start &&
              result.event_name == L"first timer" && result.event_data.empty() && second_ptr->GetLastActivationTime() == old,
          "first match ordering/previous activation/result reset");
  Scenario();
  first_ptr->SetLastActivationTime(previous);  // Same rollback used when job admission fails.
  Require(events.Check(input, result, &matched, &previous) && matched == first_ptr && previous == old,
          "rejected submission could not retry same minute");
  Scenario();
  Require(
      events.Check(input, result, &matched, &previous) && matched == second_ptr && previous == old && result.event_name == L"second timer",
      "failed candidate prevented later time match");
  Scenario();
  Require(!events.Check(input, result, &matched) && !matched, "exhausted one-shot events retriggered or retained matched pointer");
  input.type = TYPE_EVENT_SYSTEM;
  input.message = WM_ENDSESSION;
  Require(!events.Check(input, result, &matched) && !matched, "container dispatched unsupported system event");
  input.type = TYPE_ACTION_COPY;
  Require(!events.Check(input, result, &matched) && !matched, "unknown event type matched");

  Scenario();
  picojson::object saved;
  Require(events.Save(saved, "events"), "heterogeneous container save");
  EventsContainer loaded;
  Require(loaded.Load(saved, "events") && loaded.GetEntriesCount() == 4, "heterogeneous container load");
  for (int index = 0; index < events.GetEntriesCount(); ++index)
    Require(loaded.GetEntry(index)->GetType() == events.GetEntry(index)->GetType() &&
                Saved(loaded.GetEntry(index)) == Saved(events.GetEntry(index)),
            "container lost event order/configuration");
  Scenario();
  EventsContainer cloned;
  cloned = events;
  cloned.GetEntry(2)->SetAlias(L"edited timer");
  dynamic_cast<EventTime*>(cloned.GetEntry(2))->SetActivationTime(Calendar(2042, 1, 1));
  Require(std::wstring(events.GetEntry(2)->GetAlias()) == L"first timer" && first_ptr->GetActivationTime() == start,
          "container clone shared event ownership");
  Scenario();
  auto malformed = saved;
  picojson::object loaded_before;
  Require(loaded.Save(loaded_before, "events"), "negative-load baseline");
  malformed["events"].get<picojson::array>()[1].get<picojson::object>()["type"] = picojson::value(int64_t(TYPE_ACTION_COPY));
  Require(!loaded.Load(malformed, "events") && loaded.GetEntriesCount() == 4 && loaded.GetEntry(1)->GetType() == TYPE_EVENT_DEVICE,
          "invalid factory type replaced existing container");
  picojson::object loaded_after;
  Require(loaded.Save(loaded_after, "events") && picojson::value(loaded_after).serialize() == picojson::value(loaded_before).serialize(),
          "rejected event container load changed another entry or its configuration");
}
}  // namespace

void RunEventTests() {
  scenarios = 0;
  event_name = "registry";

  struct EventCase {
    EntryType type;
    const char* name;
    int image;
    void (*run)();
  };

  const EventCase cases[] = {{TYPE_EVENT_TIME, "time", ICON_EVENT_TIME, TestTime},
                             {TYPE_EVENT_DEVICE, "device", ICON_EVENT_DEVICE, TestDevice},
                             {TYPE_EVENT_SYSTEM, "system", ICON_EVENT_SYSTEM, TestSystem}};
  EventsContainer factory;
  size_t discovered = 0;
  for (int id = 0; id <= 0xFF; ++id) {
    std::unique_ptr<Entry> entry(factory.GetNew(static_cast<EntryType>(id)));
    if (!entry)
      continue;
    Require(dynamic_cast<Event*>(entry.get()) && std::any_of(std::begin(cases),
                                                             std::end(cases),
                                                             [&](const EventCase& row) {
                                                               return row.type == entry->GetType();
                                                             }),
            "factory event has no focused tests");
    ++discovered;
  }
  Require(discovered == _countof(cases), "event test catalog differs from factory");
  for (const auto& row : cases) {
    event_name = row.name;
    const size_t before = scenarios;
    CheckModel(row.type, row.image);
    row.run();
    std::cout << "event " << row.name << ": " << scenarios - before << " model/decision scenarios passed\n";
  }
  const size_t before = scenarios;
  TestDispatcher();
  TestContainer();
  std::cout << "event dispatcher/container: " << scenarios - before << " scenarios passed\n";
  std::cout << "all " << discovered << " event types passed " << scenarios
            << " scenarios; calendar inputs/device notifications controlled\n";
}
