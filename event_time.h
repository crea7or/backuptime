// Document modified at : Thursday, May 13, 2010 9:13:51 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CEEventTime.h: interface for the CEEventTime class.
#pragma once

#include "images.h"
#include "event.h"
#include "compact_time.h"

#pragma region enums and masks

// values can not be changed
enum class WEEK_DAYS: uint8_t
{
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
enum class PERIODICITY : uint8_t
{
  MINUTES = 5,
  HOURS = 4,
  DAYS = 3,
  MONTHS = 2,
  YEARS = 1,
  NO_PERIODICITY = 0,
};

#pragma endregion

// handle time events
class EventTime : public Event
{
public:
  EventTime();
  virtual ~EventTime();

  EventTime& operator=( const EventTime& l_ceTask );
  EventTime( const EventTime &l_ceTask );

  LPENTRY GetNewCopy();

  virtual BOOL GetListDispInfo( LVITEM* lp_mfcListItem );
  virtual int GetImage();

  virtual BOOL Check( const EVENT_DATA* dataPtr );
  virtual BOOL Edit( DWORD = 0 );

  void SetActivationTime( const uint64_t eventTimeSeconds );
  void SetActivationTime( const CompactTime& eventTime );
  CompactTime GetActivationTime() const;

  void SetLastActivationTime( const CompactTime& eventTime );
  CompactTime GetLastActivationTime() const;

  BOOL CompareTimes( const CompactTime& time, const CompactTime& timeDst ) const;

  WEEK_DAYS GetWeekDays() const;
  void SetWeekDays( const WEEK_DAYS days );
  BOOL GetWeekDaysFilter( const WEEK_DAYS days ) const;
  void SetWeekDaysFilter( const WEEK_DAYS days, BOOL value );

  PERIODICITY GetPeriodicity() const;
  uint32_t GetPeriodicityValue() const;
  void SetSelectedPeriodicity( PERIODICITY period );
  void SetPeriodicityValue( uint32_t value );

  virtual bool Save( picojson::object& entryObject );
  virtual bool Load( picojson::object& entryObject );

protected:

  BOOL CheckForWeekDay( const uint32_t dayOfWeek ) const;

  // get period in the number of minutes
  uint64_t GetPeriodicityMinutes() const;

  CompactTime lastActivationTime;
  CompactTime eventActivationTime;

  PERIODICITY periodicitySelected;
  uint32_t periodicityValue;
  WEEK_DAYS weekDaysFilter;

};

typedef EventTime* LPEVENTTIME;
