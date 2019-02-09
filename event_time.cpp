// Document modified at : Thursday, May 13, 2010 9:13:51 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CEEventTime.cpp: implementation of the CEEventTime class.
#include "stdafx.h"
#include "event_time.h"
#include "event_time_dialog.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

inline WEEK_DAYS operator |( WEEK_DAYS a, WEEK_DAYS b )
{
  return static_cast< WEEK_DAYS >( static_cast< uint8_t >( a ) | static_cast< uint8_t >( b ) );
}

inline WEEK_DAYS operator &( WEEK_DAYS a, WEEK_DAYS b )
{
  return static_cast< WEEK_DAYS >( static_cast< uint8_t >( a ) & static_cast< uint8_t >( b ) );
}

inline WEEK_DAYS operator ~( WEEK_DAYS a )
{
  return static_cast< WEEK_DAYS >( ~static_cast< uint8_t >( a ) );
}

EventTime::EventTime() : Event( TYPE_EVENT_TIME )
{
  // eventActivationTime is the current time
  lastActivationTime.data = 0;
  periodicitySelected = PERIODICITY::NO_PERIODICITY;
  weekDaysFilter = WEEK_DAYS::NO_WEEK_FILTER;
  periodicityValue = 10;
}

EventTime::~EventTime()
{}

LPENTRY EventTime::GetNewCopy()
{
  LPEVENTTIME entryPtr = new EventTime;
  *entryPtr = *this;
  return entryPtr;
}

int EventTime::GetImage()
{
  return ICON_EVENT_TIME;
}

WEEK_DAYS EventTime::GetWeekDays() const
{
  return weekDaysFilter;
}

void EventTime::SetWeekDays( const WEEK_DAYS days )
{
  weekDaysFilter = days;
}

BOOL EventTime::GetWeekDaysFilter( const WEEK_DAYS days ) const
{
  return ( weekDaysFilter & days ) != WEEK_DAYS::NO_WEEK_FILTER;
}

void EventTime::SetWeekDaysFilter( const WEEK_DAYS days, BOOL value )
{
  if ( value )
  {
    weekDaysFilter = weekDaysFilter | days;
  }
  else
  {
    weekDaysFilter = weekDaysFilter & ( ~days );
  }
}

PERIODICITY EventTime::GetPeriodicity() const
{
  return periodicitySelected;
}

uint32_t EventTime::GetPeriodicityValue() const
{
  return periodicityValue;
}

void EventTime::SetSelectedPeriodicity( PERIODICITY period )
{
  periodicitySelected = period;
}

void EventTime::SetPeriodicityValue( uint32_t value )
{
  periodicityValue = value;
}

void EventTime::SetActivationTime( const uint64_t eventTimeSeconds )
{
  eventActivationTime.SetFromMinutes( eventTimeSeconds / 60 );
}

void EventTime::SetActivationTime( const CompactTime& time )
{
  eventActivationTime = time;
  SYSTEMTIME st( time.ToSystemTime());
  CEHelper::GetTimeDateFormat( &st, NULL, NULL, &m_csInfo, LOCALE_SSHORTDATE, TRUE );
}

CompactTime EventTime::GetActivationTime() const
{
  return eventActivationTime;
}


bool EventTime::Save( picojson::object& entryObject )
{
  Event::Save( entryObject );

  entryObject[ "event_activation_time" ] = picojson::value( ( int64_t )eventActivationTime.GetInMinutes());
  entryObject[ "week_days_filter" ] = picojson::value( ( int64_t )weekDaysFilter );
  entryObject[ "periodicity_selected" ] = picojson::value(( int64_t )periodicitySelected );
  entryObject[ "periodicity_value" ] = picojson::value(( int64_t )periodicityValue );

  return true;
}

bool EventTime::Load( picojson::object& entryObject )
{
  Event::Load( entryObject );

  eventActivationTime.SetFromMinutes(( uint32_t )picojson::getInt64( entryObject, "event_activation_time", 0 ));
  weekDaysFilter = ( WEEK_DAYS )picojson::getInt64( entryObject, "week_days_filter", 0 );
  periodicitySelected = ( PERIODICITY )picojson::getInt64( entryObject, "periodicity_selected", 0 );
  periodicityValue = ( uint32_t )picojson::getInt64( entryObject, "periodicity_value", 0 );

  return true;
}

BOOL EventTime::GetListDispInfo( LVITEM* listItemPtr )
{
  BOOL result = FALSE;
  result = Event::GetListDispInfo( listItemPtr );
  if ( listItemPtr->mask & LVIF_IMAGE )
  {
    listItemPtr->iImage = GetImage();
  }
  return result;
}

BOOL EventTime::Check( const EVENT_DATA* dataPtr, EVENT_RESULT& triggerResult )
{
  BOOL result = FALSE;

  // avoid double check
  if ( lastActivationTime != dataPtr->time )
  {
    // check for week day filter - pass if match
    if ( CheckForWeekDay( dataPtr->time.GetDayOfWeek()) )
    {
      if ( periodicitySelected != PERIODICITY::NO_PERIODICITY )
      {
        // if periodicity countable
        if ( periodicitySelected == PERIODICITY::DAYS ||
             periodicitySelected == PERIODICITY::HOURS ||
             periodicitySelected == PERIODICITY::MINUTES )
        {
          uint64_t period = dataPtr->time.GetInMinutes() - eventActivationTime.GetInMinutes();
          uint64_t periodicity = GetPeriodicityMinutes();
          uint64_t match = period / periodicity;
          // if divides without reminder - activate
          if (( match * periodicity ) == period )
          {
            lastActivationTime = dataPtr->time;
            result = TRUE;
          }
        }
        else
        {
          // compare that the year or month is not the same and others are the same
          if ( CompareTimes( dataPtr->time, eventActivationTime ) )
          {
            lastActivationTime = dataPtr->time;
            result = TRUE;
          }
        }
      }
      else
      {
        // no periodicity, just compare times and activate if they are match
        if ( dataPtr->time == eventActivationTime )
        {
          lastActivationTime = dataPtr->time;
          result = TRUE;
        }
      }
    }
  }

  if ( result )
  {
    triggerResult.time = lastActivationTime;
    triggerResult.type = TYPE_EVENT_TIME;
  }

  return result;
}

// get period in the number of minutes
uint64_t EventTime::GetPeriodicityMinutes() const
{
  uint64_t result = 0;
  if ( periodicitySelected == PERIODICITY::DAYS )
  {
    result = 60 * 24 * periodicityValue;
  }
  else if ( periodicitySelected == PERIODICITY::HOURS )
  {
    result = 60 * periodicityValue;
  }
  else if ( periodicitySelected == PERIODICITY::MINUTES )
  {
    result = periodicityValue;
  }
  return result;
}

BOOL EventTime::CheckForWeekDay( const uint32_t dayToCheck ) const
{
  if ( weekDaysFilter != WEEK_DAYS::NO_WEEK_FILTER )
  {
    return ( weekDaysFilter & static_cast< WEEK_DAYS>( 1 << dayToCheck )) != WEEK_DAYS::NO_WEEK_FILTER;
  }
  else
  {
    return TRUE;
  }
}

// compate two compact times including check for periodicity in years and months
BOOL EventTime::CompareTimes( const CompactTime& timeSrc, const CompactTime& timeDst ) const
{
  // compare in order of higher frequency
  if ( timeSrc.GetMinute() != timeDst.GetMinute())
  {
    return FALSE;
  }

  if ( timeSrc.GetHour() != timeDst.GetHour())
  {
    return FALSE;
  }

  if ( timeSrc.GetDay() != timeDst.GetDay() )
  {
    return FALSE;
  }

  // if not months - chekc month
  if ( periodicitySelected != PERIODICITY::MONTHS )
  {
    if ( timeSrc.GetMonth() != timeDst.GetMonth() )
    {
      return FALSE;
    }
    // if not months and not years
    if ( periodicitySelected != PERIODICITY::YEARS )
    {
      if ( timeSrc.GetYear() != timeDst.GetYear() )
      {
        return FALSE;
      }
    }
  }
  return TRUE;
}

BOOL EventTime::Edit( DWORD )
{
  BOOL result = FALSE;
  EventTimeDialog l_mfcDiaog( this );
  if ( l_mfcDiaog.DoModal() == IDOK )
  {
    result = TRUE;
  }
  return result;
}
