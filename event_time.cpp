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
  m_mfcActivationTime = CTime::GetCurrentTime();

  m_boolDaysOfWeekFilter = FALSE;
  m_boolPereodicityFilter = FALSE;

  m_boolFriday = FALSE;
  m_boolMonday = FALSE;
  m_boolSunday = FALSE;
  m_boolSaturday = FALSE;
  m_boolThursday = FALSE;
  m_boolTuesday = FALSE;
  m_boolWednesday = FALSE;

  m_intPereodicitySelection = 0;
  m_intDaysCount = 10;
  m_intHoursCount = 12;
  m_intMinutesCount = 30;
}

EventTime::~EventTime()
{}

EventTime& EventTime::operator=( const EventTime & l_ceEvent )
{
  Event::operator =( l_ceEvent );

  m_mfcActivationTime = l_ceEvent.m_mfcActivationTime;
  m_mfcLastActivationTime = l_ceEvent.m_mfcLastActivationTime;

  m_boolDaysOfWeekFilter = l_ceEvent.m_boolDaysOfWeekFilter;
  m_boolPereodicityFilter = l_ceEvent.m_boolPereodicityFilter;

  m_boolFriday = l_ceEvent.m_boolFriday;
  m_boolMonday = l_ceEvent.m_boolMonday;
  m_boolSunday = l_ceEvent.m_boolSunday;
  m_boolSaturday = l_ceEvent.m_boolSaturday;
  m_boolThursday = l_ceEvent.m_boolThursday;
  m_boolTuesday = l_ceEvent.m_boolTuesday;
  m_boolWednesday = l_ceEvent.m_boolWednesday;

  m_intPereodicitySelection = l_ceEvent.m_intPereodicitySelection;
  m_intDaysCount = l_ceEvent.m_intDaysCount;
  m_intHoursCount = l_ceEvent.m_intHoursCount;
  m_intMinutesCount = l_ceEvent.m_intMinutesCount;

  return *this;
}

EventTime::EventTime( const EventTime &l_ceEvent ) // copy
{
  *this = l_ceEvent;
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

BOOL EventTime::GetFridayFilter()
{
  return m_boolFriday;
}

BOOL EventTime::GetMondayFilter()
{
  return m_boolMonday;
}

BOOL EventTime::GetSundayFilter()
{
  return m_boolSunday;
}

BOOL EventTime::GetSaturdayFilter()
{
  return m_boolSaturday;
}

BOOL EventTime::GetThursdayFilter()
{
  return m_boolThursday;
}

BOOL EventTime::GetTuesdayFilter()
{
  return m_boolTuesday;
}

BOOL EventTime::GetWednesdayFilter()
{
  return m_boolWednesday;
}

void EventTime::SetFridayFilter( const BOOL l_boolFriday )
{
  m_boolFriday = l_boolFriday;
}

void EventTime::SetMondayFilter( const BOOL l_boolMonday )
{
  m_boolMonday = l_boolMonday;
}

void EventTime::SetSundayFilter( const BOOL l_boolSunday )
{
  m_boolSunday = l_boolSunday;
}

void EventTime::SetSaturdayFilter( const BOOL l_boolSaturday )
{
  m_boolSaturday = l_boolSaturday;
}

void EventTime::SetThursdayFilter( const BOOL l_boolThursday )
{
  m_boolThursday = l_boolThursday;
}

void EventTime::SetTuesdayFilter( const BOOL l_boolTuesday )
{
  m_boolTuesday = l_boolTuesday;
}

void EventTime::SetWednesdayFilter( const BOOL l_boolWednesday )
{
  m_boolWednesday = l_boolWednesday;
}

//	int		m_intPereodicitySelection;
//	int		m_intDaysCount;
//	int		m_intHoursCount;
//	int		m_intMinutesCount;
int EventTime::GetPereodicitySelectionFilter()
{
  return m_intPereodicitySelection;
}

int EventTime::GetDaysCountFilter()
{
  return m_intDaysCount;
}

int EventTime::GetHoursCountFilter()
{
  return m_intHoursCount;
}

int EventTime::GetMinutesCountFilter()
{
  return m_intMinutesCount;
}

void EventTime::SetPereodicitySelectionFilter( const int l_intPereodicitySelection )
{
  m_intPereodicitySelection = l_intPereodicitySelection;
}

void EventTime::SetDaysCountFilter( const int l_intDaysCount )
{
  m_intDaysCount = l_intDaysCount;
}

void EventTime::SetHoursCountFilter( const int l_intHoursCount )
{
  m_intHoursCount = l_intHoursCount;
}

void EventTime::SetMinutesCountFilter( const int l_intMinutesCount )
{
  m_intMinutesCount = l_intMinutesCount;
}

BOOL EventTime::GetPereodicityFilter()
{
  return m_boolPereodicityFilter;
}

BOOL EventTime::GetDaysOfWeekFilter()
{
  return m_boolDaysOfWeekFilter;
}

void EventTime::SetPereodicityFilter( const BOOL l_boolPereodicityFilter )
{
  m_boolPereodicityFilter = l_boolPereodicityFilter;
}

void EventTime::SetDaysOfWeekFilter( const BOOL l_boolDaysOfWeekFilter )
{
  m_boolDaysOfWeekFilter = l_boolDaysOfWeekFilter;
}

void EventTime::SetActivationTime( const CTime* lp_mfcTime )
{
  m_mfcActivationTime = *lp_mfcTime;
  CEHelper::GetTDFormat( &m_mfcActivationTime, &m_csInfo, TRUE );
}

CTime* EventTime::GetActivationTime()
{
  return &m_mfcActivationTime;
}

void EventTime::SetLastActivationTime( const CTime* lp_mfcTime )
{
  m_mfcLastActivationTime = *lp_mfcTime;
}

CTime* EventTime::GetLastActivationTime()
{
  return &m_mfcLastActivationTime;
}

BOOL EventTime::Serialize( CArchive* mfcArchivePtr )
{
  BOOL result = TRUE;
  Entry::Serialize( mfcArchivePtr );
  if ( mfcArchivePtr->IsStoring())
  {
    *mfcArchivePtr << m_mfcActivationTime;
    *mfcArchivePtr << m_mfcLastActivationTime;
    *mfcArchivePtr << m_boolDaysOfWeekFilter;
    *mfcArchivePtr << m_boolPereodicityFilter;
    *mfcArchivePtr << m_boolFriday;
    *mfcArchivePtr << m_boolMonday;
    *mfcArchivePtr << m_boolSunday;
    *mfcArchivePtr << m_boolSaturday;
    *mfcArchivePtr << m_boolThursday;
    *mfcArchivePtr << m_boolTuesday;
    *mfcArchivePtr << m_boolWednesday;
    *mfcArchivePtr << m_intPereodicitySelection;
    *mfcArchivePtr << m_intDaysCount;
    *mfcArchivePtr << m_intHoursCount;
    *mfcArchivePtr << m_intMinutesCount;
  }
  else
  {
    *mfcArchivePtr >> m_mfcActivationTime;
    *mfcArchivePtr >> m_mfcLastActivationTime;
    *mfcArchivePtr >> m_boolDaysOfWeekFilter;
    *mfcArchivePtr >> m_boolPereodicityFilter;
    *mfcArchivePtr >> m_boolFriday;
    *mfcArchivePtr >> m_boolMonday;
    *mfcArchivePtr >> m_boolSunday;
    *mfcArchivePtr >> m_boolSaturday;
    *mfcArchivePtr >> m_boolThursday;
    *mfcArchivePtr >> m_boolTuesday;
    *mfcArchivePtr >> m_boolWednesday;
    *mfcArchivePtr >> m_intPereodicitySelection;
    *mfcArchivePtr >> m_intDaysCount;
    *mfcArchivePtr >> m_intHoursCount;
    *mfcArchivePtr >> m_intMinutesCount;
  }
  return result;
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

BOOL EventTime::Check( const EVENT_DATA* dataPtr ) // Zero seconds in container!!!
{
  BOOL result = FALSE;
  SetActive( FALSE );

  // recreate compact time object
  COMPACT_TIME ct( dataPtr->DATA.compactTime );

  if ( lastActivationTime != ct )
  {
    if ( CheckForWeekDay( ct.GetDayOfWeek()) )
    {
      if ( m_boolPereodicityFilter )
      {
        if ( m_intPereodicitySelection > 1 )
        {
          LONGLONG l_longTime, l_longPereodicity, l_longResult;
          CTimeSpan l_mfcTimesSpan, l_mfcPereodicitySpan;
          l_mfcTimesSpan = timeToCheck - m_mfcActivationTime;
          GetPereodicitySpan( &l_mfcPereodicitySpan );
          l_longTime = l_mfcTimesSpan.GetTotalSeconds();
          l_longPereodicity = l_mfcPereodicitySpan.GetTotalSeconds();
          l_longResult = l_longTime / l_longPereodicity;
          if ( ( l_longResult * l_longPereodicity ) == l_longTime )
          {
            SetActive( TRUE );
            m_mfcLastActivationTime = *lp_mfcCheckTime;
            result = TRUE;
          }
        }
        else
        {
          if ( CompareTimes( lp_mfcCheckTime, &m_mfcActivationTime ) )
          {
            SetActive( TRUE );
            m_mfcLastActivationTime = *lp_mfcCheckTime;
            result = TRUE;
          }
        }
      }
      else
      {
        if ( *lp_mfcCheckTime == m_mfcActivationTime )
        {
          SetActive( TRUE );
          m_mfcLastActivationTime = *lp_mfcCheckTime;
          result = TRUE;
        }
      }
    }
  }
  return result;
}


BOOL EventTime::Check( const CTime* lp_mfcCheckTime ) // Zero seconds in container!!!
{
  BOOL result = FALSE;
  SetActive( FALSE );
  if ( *lp_mfcCheckTime != m_mfcLastActivationTime )
  {
    if ( CheckForWeekDay( lp_mfcCheckTime ))
    {
      if ( m_boolPereodicityFilter )
      {
        if ( m_intPereodicitySelection > 1 )
        {
          LONGLONG l_longTime, l_longPereodicity, l_longResult;
          CTimeSpan l_mfcTimesSpan, l_mfcPereodicitySpan;
          l_mfcTimesSpan = *lp_mfcCheckTime - m_mfcActivationTime;
          GetPereodicitySpan( &l_mfcPereodicitySpan );
          l_longTime = l_mfcTimesSpan.GetTotalSeconds();
          l_longPereodicity = l_mfcPereodicitySpan.GetTotalSeconds();
          l_longResult = l_longTime / l_longPereodicity;
          if (( l_longResult * l_longPereodicity ) == l_longTime )
          {
            SetActive( TRUE );
            m_mfcLastActivationTime = *lp_mfcCheckTime;
            result = TRUE;
          }
        }
        else
        {
          if ( CompareTimes( lp_mfcCheckTime, &m_mfcActivationTime ))
          {
            SetActive( TRUE );
            m_mfcLastActivationTime = *lp_mfcCheckTime;
            result = TRUE;
          }
        }
      }
      else
      {
        if ( *lp_mfcCheckTime == m_mfcActivationTime )
        {
          SetActive( TRUE );
          m_mfcLastActivationTime = *lp_mfcCheckTime;
          result = TRUE;
        }
      }
    }
  }
  return result;
}

BOOL EventTime::GetPereodicitySpan( CTimeSpan* lp_mfcTimeSpan )
{
  BOOL result = FALSE;
  if ( m_intPereodicitySelection == 2 )
  {
    CTimeSpan l_mfcSpan( m_intDaysCount, 0, 0, 0 );
    *lp_mfcTimeSpan = l_mfcSpan;
    result = TRUE;
  }
  else if ( m_intPereodicitySelection == 3 )
  {
    CTimeSpan l_mfcSpan( 0, m_intHoursCount, 0, 0 );
    *lp_mfcTimeSpan = l_mfcSpan;
    result = TRUE;
  }
  else if ( m_intPereodicitySelection == 4 )
  {
    CTimeSpan l_mfcSpan( 0, 0, m_intMinutesCount, 0 );
    *lp_mfcTimeSpan = l_mfcSpan;
    result = TRUE;
  }
  return result;
}

BOOL EventTime::CheckForWeekDay( const uint32_t dayOfWeek )
{
  BOOL result = FALSE;
  if ( m_boolDaysOfWeekFilter )
  {
    switch ( dayOfWeek )
    {
      case 1: // sunday
        result = m_boolSunday;
        break;
      case 2: // monday
        result = m_boolMonday;
        break;
      case 3: // tuesday
        result = m_boolTuesday;
        break;
      case 4: // wednesday
        result = m_boolWednesday;
        break;
      case 5: // thursday
        result = m_boolThursday;
        break;
      case 6: // friday
        result = m_boolFriday;
        break;
      case 7: // saturday
        result = m_boolSaturday;
        break;
    };
  }
  else
  {
    result = TRUE;
  }
  return result;
}

BOOL EventTime::CompareTimes( const COMPACT_TIME& timeSrc, const COMPACT_TIME& timeDst ) const
{
  BOOL result = FALSE;
  if ( m_intPereodicitySelection > 1 )
  {
    if ( timeSrc.GetYear() != timeDst.GetYear() )
    {
      return result;
    }
  }
  if ( m_intPereodicitySelection != 1 )
  {
    if ( timeSrc.GetMonth() != timeDst.GetMonth() )
    {
      return result;
    }
  }
  if ( timeSrc.GetDay() != timeDst.GetDay() )
  {
    return result;
  }
  if ( timeSrc.GetHour() != timeDst.GetHour() )
  {
    return result;
  }
  if ( timeSrc.GetMinute() != timeDst.GetMinute() )
  {
    return result;
  }
  result = TRUE;
  return result;
}

BOOL EventTime::CheckForWeekDay( const CTime* lp_mfcCheckTime )
{
  BOOL result = FALSE;
  if ( m_boolDaysOfWeekFilter )
  {
    int l_intDayOfWeek = lp_mfcCheckTime->GetDayOfWeek();
    switch ( l_intDayOfWeek )
    {
      case 1: // sunday
        result = m_boolSunday;
        break;
      case 2: // monday
        result = m_boolMonday;
        break;
      case 3: // tuesday
        result = m_boolTuesday;
        break;
      case 4: // wednesday
        result = m_boolWednesday;
        break;
      case 5: // thursday
        result = m_boolThursday;
        break;
      case 6: // friday
        result = m_boolFriday;
        break;
      case 7: // saturday
        result = m_boolSaturday;
        break;
    };
  }
  else
  {
    result = TRUE;
  }
  return result;
}

BOOL EventTime::CompareTimes( const CTime* lp_mfcTimeSrc, const CTime* lp_mfcTimeDst )
{
  BOOL result = FALSE;
  if ( m_intPereodicitySelection > 1 )
  {
    if ( lp_mfcTimeSrc->GetYear() != lp_mfcTimeDst->GetYear())
    {
      return result;
    }
  }
  if ( m_intPereodicitySelection != 1 )
  {
    if ( lp_mfcTimeSrc->GetMonth() != lp_mfcTimeDst->GetMonth())
    {
      return result;
    }
  }
  if ( lp_mfcTimeSrc->GetDay() != lp_mfcTimeDst->GetDay())
  {
    return result;
  }
  if ( lp_mfcTimeSrc->GetHour() != lp_mfcTimeDst->GetHour())
  {
    return result;
  }
  if ( lp_mfcTimeSrc->GetMinute() != lp_mfcTimeDst->GetMinute())
  {
    return result;
  }
  result = TRUE;
  return result;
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
