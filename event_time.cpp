// Document modified at : Thursday, May 13, 2010 9:13:51 PM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"

#include "event_time.h"

#include "event_time_dialog.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

inline WEEK_DAYS operator|(WEEK_DAYS a, WEEK_DAYS b) {
  return static_cast<WEEK_DAYS>(static_cast<uint8_t>(a) | static_cast<uint8_t>(b));
}

inline WEEK_DAYS operator&(WEEK_DAYS a, WEEK_DAYS b) {
  return static_cast<WEEK_DAYS>(static_cast<uint8_t>(a) & static_cast<uint8_t>(b));
}

inline WEEK_DAYS operator~(WEEK_DAYS a) {
  return static_cast<WEEK_DAYS>(~static_cast<uint8_t>(a));
}

EventTime::EventTime() : Event(TYPE_EVENT_TIME) {
  // eventActivationTime is the current time
  lastActivationTime.data = 0;
  periodicitySelected = PERIODICITY::NO_PERIODICITY;
  weekDaysFilter = WEEK_DAYS::NO_WEEK_FILTER;
  periodicityValue = 10;
}

EventTime::~EventTime() {
}

LPENTRY EventTime::GetNewCopy() {
  LPEVENTTIME entryPtr = new EventTime;
  *entryPtr = *this;
  return entryPtr;
}

int EventTime::GetImage() {
  return ICON_EVENT_TIME;
}

WEEK_DAYS EventTime::GetWeekDays() const {
  return weekDaysFilter;
}

void EventTime::SetWeekDays(const WEEK_DAYS days) {
  weekDaysFilter = days;
}

BOOL EventTime::GetWeekDaysFilter(const WEEK_DAYS days) const {
  return (weekDaysFilter & days) != WEEK_DAYS::NO_WEEK_FILTER;
}

void EventTime::SetWeekDaysFilter(const WEEK_DAYS days, BOOL value) {
  if (value) {
    weekDaysFilter = weekDaysFilter | days;
  } else {
    weekDaysFilter = weekDaysFilter & (~days);
  }
}

PERIODICITY EventTime::GetPeriodicity() const {
  return periodicitySelected;
}

uint32_t EventTime::GetPeriodicityValue() const {
  return periodicityValue;
}

void EventTime::SetSelectedPeriodicity(PERIODICITY period) {
  periodicitySelected = period;
}

void EventTime::SetPeriodicityValue(uint32_t value) {
  periodicityValue = value;
}

BOOL EventTime::ConfigurePeriodicity(BOOL enabled, PERIODICITY period, uint32_t value) {
  if (!enabled) {
    periodicitySelected = PERIODICITY::NO_PERIODICITY;
    periodicityValue = 1;
    return TRUE;
  }
  if (period < PERIODICITY::YEARS || period > PERIODICITY::MINUTES || value == 0 || value > 65000) {
    return FALSE;
  }
  periodicitySelected = period;
  periodicityValue = (period == PERIODICITY::YEARS || period == PERIODICITY::MONTHS) ? 1 : value;
  return TRUE;
}

void EventTime::SetActivationTime(const uint64_t eventTimeSeconds) {
  eventActivationTime.SetFromMinutes(eventTimeSeconds / 60);
}

void EventTime::SetActivationTime(const CompactTime& time) {
  eventActivationTime = time;
  SYSTEMTIME st(time.ToSystemTime());
  CEHelper::GetTimeDateFormat(&st, NULL, NULL, &description, LOCALE_SSHORTDATE, TRUE);
}

CompactTime EventTime::GetActivationTime() const {
  return eventActivationTime;
}

bool EventTime::Save(picojson::object& entryObject) {
  Event::Save(entryObject);

  entryObject["event_activation_time"] = picojson::value((int64_t)eventActivationTime.GetInMinutes());
  entryObject["week_days_filter"] = picojson::value((int64_t)weekDaysFilter);
  entryObject["periodicity_selected"] = picojson::value((int64_t)periodicitySelected);
  entryObject["periodicity_value"] = picojson::value((int64_t)periodicityValue);

  return true;
}

bool EventTime::Load(picojson::object& entryObject) {
  const int64_t minutes = picojson::getInt64(entryObject, "event_activation_time", -1);
  const int64_t days = picojson::getInt64(entryObject, "week_days_filter", 0);
  const int64_t period = picojson::getInt64(entryObject, "periodicity_selected", 0);
  const int64_t value = picojson::getInt64(entryObject, "periodicity_value", 0);
  CompactTime activation(0);
  if (minutes < 0 || !activation.SetFromMinutes(static_cast<uint64_t>(minutes)) || days < 0 || days > 127 || period < 0 ||
      period > static_cast<int64_t>(PERIODICITY::MINUTES) || value < 0 || value > MAXDWORD || (period != 0 && value == 0) ||
      (period > 0 && period <= static_cast<int64_t>(PERIODICITY::MONTHS) && value != 1) || !Event::Load(entryObject)) {
    return false;
  }
  eventActivationTime = activation;
  weekDaysFilter = static_cast<WEEK_DAYS>(days);
  periodicitySelected = static_cast<PERIODICITY>(period);
  periodicityValue = static_cast<uint32_t>(value);

  return true;
}

BOOL EventTime::GetListDispInfo(LVITEM* listItemPtr) {
  BOOL result = FALSE;
  result = Event::GetListDispInfo(listItemPtr);
  if (listItemPtr->mask & LVIF_IMAGE) {
    listItemPtr->iImage = GetImage();
  }
  return result;
}

BOOL EventTime::Check(const EVENT_DATA& eventData, EVENT_RESULT& triggerResult) {
  BOOL result = FALSE;
  if (!eventData.time.IsValid() || !eventActivationTime.IsValid() || eventData.time.GetInMinutes() < eventActivationTime.GetInMinutes() ||
      static_cast<uint8_t>(periodicitySelected) > static_cast<uint8_t>(PERIODICITY::MINUTES) ||
      (periodicitySelected != PERIODICITY::NO_PERIODICITY && periodicityValue == 0) ||
      ((periodicitySelected == PERIODICITY::MONTHS || periodicitySelected == PERIODICITY::YEARS) && periodicityValue != 1)) {
    return FALSE;
  }

  // avoid double check
  if (lastActivationTime != eventData.time) {
    // check for week day filter - pass if match
    if (CheckForWeekDay(eventData.time.GetDayOfWeek())) {
      if (periodicitySelected != PERIODICITY::NO_PERIODICITY) {
        // if periodicity countable
        if (periodicitySelected == PERIODICITY::DAYS || periodicitySelected == PERIODICITY::HOURS ||
            periodicitySelected == PERIODICITY::MINUTES) {
          uint64_t period = eventData.time.GetInMinutes() - eventActivationTime.GetInMinutes();
          uint64_t periodicity = GetPeriodicityMinutes();
          // if divides without reminder - activate
          if (periodicity != 0 && period % periodicity == 0) {
            lastActivationTime = eventData.time;
            result = TRUE;
          }
        } else {
          // compare that the year or month is not the same and others are the same
          if (CompareTimes(eventData.time, eventActivationTime)) {
            lastActivationTime = eventData.time;
            result = TRUE;
          }
        }
      } else {
        // no periodicity, just compare times and activate if they are match
        if (eventData.time == eventActivationTime) {
          lastActivationTime = eventData.time;
          result = TRUE;
        }
      }
    }
  }

  if (result) {
    FillResult(triggerResult);
  }

  return result;
}

// get period in the number of minutes
uint64_t EventTime::GetPeriodicityMinutes() const {
  uint64_t result = 0;
  if (periodicitySelected == PERIODICITY::DAYS) {
    result = uint64_t(60) * 24 * periodicityValue;
  } else if (periodicitySelected == PERIODICITY::HOURS) {
    result = uint64_t(60) * periodicityValue;
  } else if (periodicitySelected == PERIODICITY::MINUTES) {
    result = periodicityValue;
  }
  return result;
}

BOOL EventTime::CheckForWeekDay(const uint32_t dayToCheck) const {
  if (weekDaysFilter != WEEK_DAYS::NO_WEEK_FILTER) {
    return (weekDaysFilter & static_cast<WEEK_DAYS>(1 << dayToCheck)) != WEEK_DAYS::NO_WEEK_FILTER;
  } else {
    return TRUE;
  }
}

// compate two compact times including check for periodicity in years and months
BOOL EventTime::CompareTimes(const CompactTime& timeSrc, const CompactTime& timeDst) const {
  // compare in order of higher frequency
  if (timeSrc.GetMinute() != timeDst.GetMinute()) {
    return FALSE;
  }

  if (timeSrc.GetHour() != timeDst.GetHour()) {
    return FALSE;
  }

  if (timeSrc.GetDay() != timeDst.GetDay()) {
    return FALSE;
  }

  // if not months - chekc month
  if (periodicitySelected != PERIODICITY::MONTHS) {
    if (timeSrc.GetMonth() != timeDst.GetMonth()) {
      return FALSE;
    }
    // if not months and not years
    if (periodicitySelected != PERIODICITY::YEARS) {
      if (timeSrc.GetYear() != timeDst.GetYear()) {
        return FALSE;
      }
    }
  }
  return TRUE;
}

BOOL EventTime::Edit(DWORD) {
  BOOL result = FALSE;
  EventTimeDialog l_mfcDiaog(this);
  if (l_mfcDiaog.DoModal() == IDOK) {
    result = TRUE;
  }
  return result;
}
