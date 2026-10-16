// Document modified at : Thursday, May 13, 2010 9:13:51 PM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"

#include "event_time.h"


#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

inline WeekDays operator|(WeekDays a, WeekDays b) {
  return static_cast<WeekDays>(static_cast<uint8_t>(a) | static_cast<uint8_t>(b));
}

inline WeekDays operator&(WeekDays a, WeekDays b) {
  return static_cast<WeekDays>(static_cast<uint8_t>(a) & static_cast<uint8_t>(b));
}

inline WeekDays operator~(WeekDays a) {
  return static_cast<WeekDays>(~static_cast<uint8_t>(a));
}

EventTime::EventTime() : Event(TYPE_EVENT_TIME) {
  // eventActivationTime is the current time
  last_activation_time_.data_ = 0;
  periodicity_selected_ = Periodicity::NO_PERIODICITY;
  week_days_filter_ = WeekDays::NO_WEEK_FILTER;
  periodicity_value_ = 10;
}

EventTime::~EventTime() {
}

EntryPointer EventTime::GetNewCopy() {
  EventTimePointer entry = new EventTime;
  *entry = *this;
  return entry;
}

WeekDays EventTime::GetWeekDays() const {
  return week_days_filter_;
}

void EventTime::SetWeekDays(const WeekDays days) {
  week_days_filter_ = days;
}

BOOL EventTime::GetWeekDaysFilter(const WeekDays days) const {
  return (week_days_filter_ & days) != WeekDays::NO_WEEK_FILTER;
}

void EventTime::SetWeekDaysFilter(const WeekDays days, BOOL value) {
  if (value) {
    week_days_filter_ = week_days_filter_ | days;
  } else {
    week_days_filter_ = week_days_filter_ & (~days);
  }
}

Periodicity EventTime::GetPeriodicity() const {
  return periodicity_selected_;
}

uint32_t EventTime::GetPeriodicityValue() const {
  return periodicity_value_;
}

void EventTime::SetSelectedPeriodicity(Periodicity period) {
  periodicity_selected_ = period;
}

void EventTime::SetPeriodicityValue(uint32_t value) {
  periodicity_value_ = value;
}

BOOL EventTime::ConfigurePeriodicity(BOOL enabled, Periodicity period, uint32_t value) {
  if (!enabled) {
    periodicity_selected_ = Periodicity::NO_PERIODICITY;
    periodicity_value_ = 1;
    return TRUE;
  }
  if (period < Periodicity::YEARS || period > Periodicity::MINUTES || value == 0 || value > 65000) {
    return FALSE;
  }
  periodicity_selected_ = period;
  periodicity_value_ = (period == Periodicity::YEARS || period == Periodicity::MONTHS) ? 1 : value;
  return TRUE;
}

void EventTime::SetActivationTime(const uint64_t event_time_seconds) {
  event_activation_time_.SetFromMinutes(event_time_seconds / 60);
}

void EventTime::SetActivationTime(const CompactTime& time) {
  event_activation_time_ = time;
  SYSTEMTIME st(time.ToSystemTime());
  CEHelper::GetTimeDateFormat(&st, NULL, NULL, &description_, LOCALE_SSHORTDATE, TRUE);
}

CompactTime EventTime::GetActivationTime() const {
  return event_activation_time_;
}

bool EventTime::Save(picojson::object& entry_object) {
  Event::Save(entry_object);

  entry_object["event_activation_time"] = picojson::value((int64_t)event_activation_time_.GetInMinutes());
  entry_object["week_days_filter"] = picojson::value((int64_t)week_days_filter_);
  entry_object["periodicity_selected"] = picojson::value((int64_t)periodicity_selected_);
  entry_object["periodicity_value"] = picojson::value((int64_t)periodicity_value_);

  return true;
}

bool EventTime::Load(picojson::object& entry_object) {
  const int64_t minutes = picojson::getInt64(entry_object, "event_activation_time", -1);
  const int64_t days = picojson::getInt64(entry_object, "week_days_filter", 0);
  const int64_t period = picojson::getInt64(entry_object, "periodicity_selected", 0);
  const int64_t value = picojson::getInt64(entry_object, "periodicity_value", 0);
  CompactTime activation(0);
  if (minutes < 0 || !activation.SetFromMinutes(static_cast<uint64_t>(minutes)) || days < 0 || days > 127 || period < 0 ||
      period > static_cast<int64_t>(Periodicity::MINUTES) || value < 0 || value > MAXDWORD || (period != 0 && value == 0) ||
      (period > 0 && period <= static_cast<int64_t>(Periodicity::MONTHS) && value != 1) || !Event::Load(entry_object)) {
    return false;
  }
  event_activation_time_ = activation;
  week_days_filter_ = static_cast<WeekDays>(days);
  periodicity_selected_ = static_cast<Periodicity>(period);
  periodicity_value_ = static_cast<uint32_t>(value);

  return true;
}

BOOL EventTime::Check(const EventData& event_data, EventResult& trigger_result) {
  BOOL result = FALSE;
  if (!event_data.time.IsValid() || !event_activation_time_.IsValid() ||
      event_data.time.GetInMinutes() < event_activation_time_.GetInMinutes() ||
      static_cast<uint8_t>(periodicity_selected_) > static_cast<uint8_t>(Periodicity::MINUTES) ||
      (periodicity_selected_ != Periodicity::NO_PERIODICITY && periodicity_value_ == 0) ||
      ((periodicity_selected_ == Periodicity::MONTHS || periodicity_selected_ == Periodicity::YEARS) && periodicity_value_ != 1)) {
    return FALSE;
  }

  // avoid double check
  if (last_activation_time_ != event_data.time) {
    // check for week day filter - pass if match
    if (CheckForWeekDay(event_data.time.GetDayOfWeek())) {
      if (periodicity_selected_ != Periodicity::NO_PERIODICITY) {
        // if periodicity countable
        if (periodicity_selected_ == Periodicity::DAYS || periodicity_selected_ == Periodicity::HOURS ||
            periodicity_selected_ == Periodicity::MINUTES) {
          uint64_t period = event_data.time.GetInMinutes() - event_activation_time_.GetInMinutes();
          uint64_t periodicity = GetPeriodicityMinutes();
          // if divides without reminder - activate
          if (periodicity != 0 && period % periodicity == 0) {
            last_activation_time_ = event_data.time;
            result = TRUE;
          }
        } else {
          // compare that the year or month is not the same and others are the same
          if (CompareTimes(event_data.time, event_activation_time_)) {
            last_activation_time_ = event_data.time;
            result = TRUE;
          }
        }
      } else {
        // no periodicity, just compare times and activate if they are match
        if (event_data.time == event_activation_time_) {
          last_activation_time_ = event_data.time;
          result = TRUE;
        }
      }
    }
  }

  if (result) {
    FillResult(trigger_result);
  }

  return result;
}

// get period in the number of minutes
uint64_t EventTime::GetPeriodicityMinutes() const {
  uint64_t result = 0;
  if (periodicity_selected_ == Periodicity::DAYS) {
    result = uint64_t(60) * 24 * periodicity_value_;
  } else if (periodicity_selected_ == Periodicity::HOURS) {
    result = uint64_t(60) * periodicity_value_;
  } else if (periodicity_selected_ == Periodicity::MINUTES) {
    result = periodicity_value_;
  }
  return result;
}

BOOL EventTime::CheckForWeekDay(const uint32_t day_to_check) const {
  if (week_days_filter_ != WeekDays::NO_WEEK_FILTER) {
    return (week_days_filter_ & static_cast<WeekDays>(1 << day_to_check)) != WeekDays::NO_WEEK_FILTER;
  } else {
    return TRUE;
  }
}

// compate two compact times including check for periodicity in years and months
BOOL EventTime::CompareTimes(const CompactTime& time_src, const CompactTime& time_dst) const {
  // compare in order of higher frequency
  if (time_src.GetMinute() != time_dst.GetMinute()) {
    return FALSE;
  }

  if (time_src.GetHour() != time_dst.GetHour()) {
    return FALSE;
  }

  if (time_src.GetDay() != time_dst.GetDay()) {
    return FALSE;
  }

  // if not months - chekc month
  if (periodicity_selected_ != Periodicity::MONTHS) {
    if (time_src.GetMonth() != time_dst.GetMonth()) {
      return FALSE;
    }
    // if not months and not years
    if (periodicity_selected_ != Periodicity::YEARS) {
      if (time_src.GetYear() != time_dst.GetYear()) {
        return FALSE;
      }
    }
  }
  return TRUE;
}
