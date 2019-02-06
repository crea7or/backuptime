// Document modified at : Thursday, May 13, 2010 9:13:51 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CEEventTime.cpp: implementation of the CEEventTime class.
#include "stdafx.h"
#include "event_time.h"
#include "CEEventTimeDlg.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

EventTime::EventTime() : Event( TYPE_EVENT_TIME )
{
  // eventActivationTime is the current time as lastActivationTime
  periodicitySelected = PERIODICITY::NO_PERIODICITY;
  weekDayFilter = WEEK_DAY::NO_WEEK_FILTER;
  periodicityValue = 10;
}

EventTime::~EventTime()
{}

EventTime& EventTime::operator=( const EventTime & eventTime )
{
  Event::operator =( eventTime );

  lastActivationTime = eventTime.lastActivationTime;
  eventActivationTime = eventTime.eventActivationTime;
  weekDayFilter = eventTime.weekDayFilter;
  periodicitySelected = eventTime.periodicitySelected;
  periodicityValue = eventTime.periodicityValue;

  return *this;
}

EventTime::EventTime( const EventTime &eventTime )
{
  *this = eventTime;
}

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

BOOL EventTime::GetWeekDayFilter( const WEEK_DAY day ) const
{
  return ( weekDayFilter & day ) > 0 ;
}

void EventTime::SetWeekDayFilter( const WEEK_DAY day, BOOL value )
{
  if ( value )
  {
    weekDayFilter |= day;
  }
  else
  {
    weekDayFilter &= ~day;
  }
}

PERIODICITY EventTime::GetSelectedPeriodicity() const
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

void EventTime::SetActivationTime( const CompactTime& time )
{
  eventActivationTime = time;
  //CEHelper::GetTDFormat( &m_mfcActivationTime, &m_csInfo, TRUE );
}

CompactTime EventTime::GetActivationTime() const
{
  return eventActivationTime;
}

void EventTime::SetLastActivationTime( const CompactTime& time )
{
  lastActivationTime = time;
}

CompactTime EventTime::GetLastActivationTime() const
{
  return lastActivationTime;
}

bool EventTime::Save( picojson::object& entryObject )
{
  Event::Save( entryObject );

  entryObject[ "last_activation_time" ] = picojson::value(( int64_t )m_mfcActivationTime.GetTime());

  entryObject[ "days_of_week" ] = picojson::value( m_boolDaysOfWeekFilter ? true : false );
  entryObject[ "pereodicity" ] = picojson::value( m_boolPereodicityFilter ? true : false );

  entryObject[ "monday" ] = picojson::value( m_boolMonday ? true : false );
  entryObject[ "tuesday" ] = picojson::value( m_boolTuesday ? true : false );
  entryObject[ "wednesday" ] = picojson::value( m_boolWednesday ? true : false );
  entryObject[ "thursday" ] = picojson::value( m_boolThursday ? true : false );
  entryObject[ "friday" ] = picojson::value( m_boolFriday ? true : false );
  entryObject[ "sunday" ] = picojson::value( m_boolSunday ? true : false );
  entryObject[ "saturday" ] = picojson::value( m_boolSaturday ? true : false );

  entryObject[ "pereodicity_selection" ] = picojson::value(( int64_t )m_intPereodicitySelection );
  entryObject[ "days_count" ] = picojson::value(( int64_t )m_intDaysCount );
  entryObject[ "hours_count" ] = picojson::value(( int64_t )m_intHoursCount );
  entryObject[ "minutes_count" ] = picojson::value(( int64_t )m_intMinutesCount );

  return true;
}

bool EventTime::Load( picojson::object& entryObject )
{
  Event::Load( entryObject );

  m_mfcActivationTime = ( __time64_t )picojson::getInt64( entryObject, "last_activation_time", 0 );

  m_boolDaysOfWeekFilter = ( BOOL )picojson::getBool( entryObject, "days_of_week", false );
  m_boolPereodicityFilter = ( BOOL )picojson::getBool( entryObject, "pereodicity", false );

  m_boolMonday = ( BOOL )picojson::getBool( entryObject, "monday", false );
  m_boolTuesday = ( BOOL )picojson::getBool( entryObject, "tuesday", false );
  m_boolWednesday = ( BOOL )picojson::getBool( entryObject, "wednesday", false );
  m_boolThursday = ( BOOL )picojson::getBool( entryObject, "thursday", false );
  m_boolFriday = ( BOOL )picojson::getBool( entryObject, "friday", false );
  m_boolSunday = ( BOOL )picojson::getBool( entryObject, "sunday", false );
  m_boolSaturday = ( BOOL )picojson::getBool( entryObject, "saturday", false );

  m_intPereodicitySelection = ( int )picojson::getInt64( entryObject, "pereodicity_selection", 0 );
  m_intDaysCount = ( int )picojson::getInt64( entryObject, "days_count", 0 );
  m_intHoursCount = ( int )picojson::getInt64( entryObject, "hours_count", 0 );
  m_intMinutesCount = ( int )picojson::getInt64( entryObject, "minutes_count", 0 );

  return true;
}

BOOL EventTime::GetListDispInfo( LVITEM* lp_mfcListItem )
{
  BOOL result = FALSE;
  result = Event::GetListDispInfo( lp_mfcListItem );
  if ( lp_mfcListItem->mask & LVIF_IMAGE )
  {
    lp_mfcListItem->iImage = GetImage();
  }
  return result;
}

BOOL EventTime::Check( const EVENT_DATA* dataPtr )
{
  BOOL result = FALSE;
  SetActive( FALSE );

  // recreate compact time object
  CompactTime ct( dataPtr->DATA.compactTime );

  //avoid double check
  if ( lastActivationTime != ct )
  {
    // check for week day filter - pass if match
    if ( CheckForWeekDay( ct.GetDayOfWeek()) )
    {
      if ( periodicitySelected != PERIODICITY::NO_PERIODICITY )
      {
        // if periodicity countable
        if ( periodicitySelected == PERIODICITY::DAYS ||
             periodicitySelected == PERIODICITY::HOURS ||
             periodicitySelected == PERIODICITY::MINUTES )
        {
          uint32_t period = ct.GetInMinutes() - eventActivationTime.GetInMinutes();
          uint32_t periodicity = GetPeriodicityMinutes();
          uint32_t match = period / periodicity;
          // if divides without reminder - activate
          if (( match * periodicity ) == period )
          {
            //SetActive( TRUE );
            lastActivationTime = ct;
            result = TRUE;
          }
        }
        else
        {
          // compare that the year or month is not the same and others are the same
          if ( CompareTimes( ct, eventActivationTime ) )
          {
            //SetActive( TRUE );
            lastActivationTime = ct;
            result = TRUE;
          }
        }
      }
      else
      {
        // no periodicity, just compare times and activate if they are match
        if ( ct == eventActivationTime )
        {
          //SetActive( TRUE );
          lastActivationTime = ct;
          result = TRUE;
        }
      }
    }
  }
  return result;
}

// get period in the number of minutes
uint32_t EventTime::GetPeriodicityMinutes()
{
  uint32_t result = 0;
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
  if ( weekDayFilter != WEEK_DAY::NO_WEEK_FILTER )
  {
    return ( weekDayFilter & ( 1 << dayToCheck )) > 0;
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
  CEEventTimeDlg l_mfcDiaog( this );
  if ( l_mfcDiaog.DoModal() == IDOK )
  {
    result = TRUE;
  }
  return result;
}
