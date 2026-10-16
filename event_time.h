// Document modified at : Thursday, May 13, 2010 9:13:51 PM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "compact_time.h"
#include "event.h"
#include "images.h"

#pragma region enums and masks

// values can not be changed
enum class WeekDays : uint8_t {
  // week day bit mask
  // should match the declaration in SYSTEMTIME
  NO_WEEK_FILTER = 0,
  SUNDAY = 1 << 0,
  MONDAY = 1 << 1,
  TUESDAY = 1 << 2,
  WEDNESDAY = 1 << 3,
  THURSDAY = 1 << 4,
  FRIDAY = 1 << 5,
  SATURDAY = 1 << 6,
};

// values can not be changed
enum class Periodicity : uint8_t {
  MINUTES = 5,
  HOURS = 4,
  DAYS = 3,
  MONTHS = 2,
  YEARS = 1,
  NO_PERIODICITY = 0,
};

#pragma endregion

// handle time events
class EventTime : public Event {
 public:

  EventTime();
  ~EventTime() override;

  EntryPointer GetNewCopy() override;

  BOOL GetListDispInfo(LVITEM* list_item) override;
  int GetImage() override;

  BOOL Check(const EventData& event_data, EventResult& trigger_result) override;
  BOOL Edit(DWORD = 0) override;

  void SetActivationTime(const uint64_t event_time_seconds);
  void SetActivationTime(const CompactTime& event_time);
  CompactTime GetActivationTime() const;

  BOOL CompareTimes(const CompactTime& time, const CompactTime& time_dst) const;

  WeekDays GetWeekDays() const;
  void SetWeekDays(const WeekDays days);
  BOOL GetWeekDaysFilter(const WeekDays days) const;
  void SetWeekDaysFilter(const WeekDays days, BOOL value);

  Periodicity GetPeriodicity() const;
  uint32_t GetPeriodicityValue() const;
  void SetSelectedPeriodicity(Periodicity period);
  void SetPeriodicityValue(uint32_t value);
  BOOL ConfigurePeriodicity(BOOL enabled, Periodicity period, uint32_t value);

  bool Save(picojson::object& entry_object) override;
  bool Load(picojson::object& entry_object) override;

 protected:

  BOOL CheckForWeekDay(const uint32_t day_of_week) const;

  // get period in the number of minutes
  uint64_t GetPeriodicityMinutes() const;

  CompactTime event_activation_time_;

  Periodicity periodicity_selected_;
  uint32_t periodicity_value_;
  WeekDays week_days_filter_;
};

using EventTimePointer = EventTime*;
