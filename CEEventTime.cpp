// Document modified at : Thursday, May 13, 2010 9:13:51 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CEEventTime.cpp: implementation of the CEEventTime class.
#include "stdafx.h"
#include "CEEventTime.h"
#include "CEEventTimeDlg.h"
//#include "CEReference.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

CEEventTime::CEEventTime() : CEEvent( TYPE_EVENT_TIME )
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

CEEventTime::~CEEventTime()
{}

CEEventTime& CEEventTime::operator=( const CEEventTime & l_ceEvent )
{
  CEEvent::operator =( l_ceEvent );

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

CEEventTime::CEEventTime( const CEEventTime &l_ceEvent ) // copy
{
  *this = l_ceEvent;
}

LPENTRY CEEventTime::GetNewCopy()
{
  LPEVENTTIME lp_ceEntry = new CEEventTime;
  *lp_ceEntry = *this;
  return lp_ceEntry;
}

int CEEventTime::GetImage()
{
  return ICON_EVENT_TIME;
}

BOOL CEEventTime::GetFridayFilter()
{
  return m_boolFriday;
}

BOOL CEEventTime::GetMondayFilter()
{
  return m_boolMonday;
}

BOOL CEEventTime::GetSundayFilter()
{
  return m_boolSunday;
}

BOOL CEEventTime::GetSaturdayFilter()
{
  return m_boolSaturday;
}

BOOL CEEventTime::GetThursdayFilter()
{
  return m_boolThursday;
}

BOOL CEEventTime::GetTuesdayFilter()
{
  return m_boolTuesday;
}

BOOL CEEventTime::GetWednesdayFilter()
{
  return m_boolWednesday;
}

void CEEventTime::SetFridayFilter( const BOOL l_boolFriday )
{
  m_boolFriday = l_boolFriday;
}

void CEEventTime::SetMondayFilter( const BOOL l_boolMonday )
{
  m_boolMonday = l_boolMonday;
}

void CEEventTime::SetSundayFilter( const BOOL l_boolSunday )
{
  m_boolSunday = l_boolSunday;
}

void CEEventTime::SetSaturdayFilter( const BOOL l_boolSaturday )
{
  m_boolSaturday = l_boolSaturday;
}

void CEEventTime::SetThursdayFilter( const BOOL l_boolThursday )
{
  m_boolThursday = l_boolThursday;
}

void CEEventTime::SetTuesdayFilter( const BOOL l_boolTuesday )
{
  m_boolTuesday = l_boolTuesday;
}

void CEEventTime::SetWednesdayFilter( const BOOL l_boolWednesday )
{
  m_boolWednesday = l_boolWednesday;
}

//	int		m_intPereodicitySelection;
//	int		m_intDaysCount;
//	int		m_intHoursCount;
//	int		m_intMinutesCount;
int CEEventTime::GetPereodicitySelectionFilter()
{
  return m_intPereodicitySelection;
}

int CEEventTime::GetDaysCountFilter()
{
  return m_intDaysCount;
}

int CEEventTime::GetHoursCountFilter()
{
  return m_intHoursCount;
}

int CEEventTime::GetMinutesCountFilter()
{
  return m_intMinutesCount;
}

void CEEventTime::SetPereodicitySelectionFilter( const int l_intPereodicitySelection )
{
  m_intPereodicitySelection = l_intPereodicitySelection;
}

void CEEventTime::SetDaysCountFilter( const int l_intDaysCount )
{
  m_intDaysCount = l_intDaysCount;
}

void CEEventTime::SetHoursCountFilter( const int l_intHoursCount )
{
  m_intHoursCount = l_intHoursCount;
}

void CEEventTime::SetMinutesCountFilter( const int l_intMinutesCount )
{
  m_intMinutesCount = l_intMinutesCount;
}

BOOL CEEventTime::GetPereodicityFilter()
{
  return m_boolPereodicityFilter;
}

BOOL CEEventTime::GetDaysOfWeekFilter()
{
  return m_boolDaysOfWeekFilter;
}

void CEEventTime::SetPereodicityFilter( const BOOL l_boolPereodicityFilter )
{
  m_boolPereodicityFilter = l_boolPereodicityFilter;
}

void CEEventTime::SetDaysOfWeekFilter( const BOOL l_boolDaysOfWeekFilter )
{
  m_boolDaysOfWeekFilter = l_boolDaysOfWeekFilter;
}

void CEEventTime::SetActivationTime( const CTime* lp_mfcTime )
{
  m_mfcActivationTime = *lp_mfcTime;
  CEHelper::GetTDFormat( &m_mfcActivationTime, &m_csInfo, TRUE );
}

CTime* CEEventTime::GetActivationTime()
{
  return &m_mfcActivationTime;
}

void CEEventTime::SetLastActivationTime( const CTime* lp_mfcTime )
{
  m_mfcLastActivationTime = *lp_mfcTime;
}

CTime* CEEventTime::GetLastActivationTime()
{
  return &m_mfcLastActivationTime;
}

BOOL CEEventTime::Serialize( CArchive* lp_mfcArchive )
{
  BOOL l_boolResult = TRUE;
  CEEntry::Serialize( lp_mfcArchive );
  if ( lp_mfcArchive->IsStoring() )
  {
    *lp_mfcArchive << m_mfcActivationTime;
    *lp_mfcArchive << m_mfcLastActivationTime;
    *lp_mfcArchive << m_boolDaysOfWeekFilter;
    *lp_mfcArchive << m_boolPereodicityFilter;
    *lp_mfcArchive << m_boolFriday;
    *lp_mfcArchive << m_boolMonday;
    *lp_mfcArchive << m_boolSunday;
    *lp_mfcArchive << m_boolSaturday;
    *lp_mfcArchive << m_boolThursday;
    *lp_mfcArchive << m_boolTuesday;
    *lp_mfcArchive << m_boolWednesday;
    *lp_mfcArchive << m_intPereodicitySelection;
    *lp_mfcArchive << m_intDaysCount;
    *lp_mfcArchive << m_intHoursCount;
    *lp_mfcArchive << m_intMinutesCount;
  }
  else
  {
    *lp_mfcArchive >> m_mfcActivationTime;
    *lp_mfcArchive >> m_mfcLastActivationTime;
    *lp_mfcArchive >> m_boolDaysOfWeekFilter;
    *lp_mfcArchive >> m_boolPereodicityFilter;
    *lp_mfcArchive >> m_boolFriday;
    *lp_mfcArchive >> m_boolMonday;
    *lp_mfcArchive >> m_boolSunday;
    *lp_mfcArchive >> m_boolSaturday;
    *lp_mfcArchive >> m_boolThursday;
    *lp_mfcArchive >> m_boolTuesday;
    *lp_mfcArchive >> m_boolWednesday;
    *lp_mfcArchive >> m_intPereodicitySelection;
    *lp_mfcArchive >> m_intDaysCount;
    *lp_mfcArchive >> m_intHoursCount;
    *lp_mfcArchive >> m_intMinutesCount;
  }
  return l_boolResult;
}

bool CEEventTime::Save( picojson::object& entryObject )
{
  CEEvent::Save( entryObject );

  entryObject[ "last_activation_time" ] = picojson::value( ( int64_t )m_mfcActivationTime.GetTime() );

  entryObject[ "days_of_week" ] = picojson::value( m_boolDaysOfWeekFilter ? true : false );
  entryObject[ "pereodicity" ] = picojson::value( m_boolPereodicityFilter ? true : false );

  entryObject[ "monday" ] = picojson::value( m_boolMonday ? true : false );
  entryObject[ "tuesday" ] = picojson::value( m_boolTuesday ? true : false );
  entryObject[ "wednesday" ] = picojson::value( m_boolWednesday ? true : false );
  entryObject[ "thursday" ] = picojson::value( m_boolThursday ? true : false );
  entryObject[ "friday" ] = picojson::value( m_boolFriday ? true : false );
  entryObject[ "sunday" ] = picojson::value( m_boolSunday ? true : false );
  entryObject[ "saturday" ] = picojson::value( m_boolSaturday ? true : false );

  entryObject[ "pereodicity_selection" ] = picojson::value( ( int64_t )m_intPereodicitySelection );
  entryObject[ "days_count" ] = picojson::value( ( int64_t )m_intDaysCount );
  entryObject[ "hours_count" ] = picojson::value( ( int64_t )m_intHoursCount );
  entryObject[ "minutes_count" ] = picojson::value( ( int64_t )m_intMinutesCount );

  return true;
}

bool CEEventTime::Load( picojson::object& entryObject )
{
  CEEvent::Load( entryObject );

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

BOOL CEEventTime::GetListDispInfo( LVITEM* lp_mfcListItem )
{
  BOOL l_boolResult = FALSE;
  l_boolResult = CEEvent::GetListDispInfo( lp_mfcListItem );
  if ( lp_mfcListItem->mask & LVIF_IMAGE )
  {
    lp_mfcListItem->iImage = GetImage();
  }
  return l_boolResult;
}

BOOL CEEventTime::Check( const UINT /*l_uintMessage*/ )
{
  return FALSE;
}

BOOL CEEventTime::Check( const CTime* lp_mfcCheckTime ) // Zero seconds in container!!!
{
  BOOL l_boolResult = FALSE;
  SetActive( FALSE );
  if ( *lp_mfcCheckTime != m_mfcLastActivationTime )
  {
    if ( CheckForWeekDay( lp_mfcCheckTime ) )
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
          if ( ( l_longResult * l_longPereodicity ) == l_longTime )
          {
            SetActive( TRUE );
            m_mfcLastActivationTime = *lp_mfcCheckTime;
            l_boolResult = TRUE;
          }
        }
        else
        {
          if ( CompareTimes( lp_mfcCheckTime, &m_mfcActivationTime ) )
          {
            SetActive( TRUE );
            m_mfcLastActivationTime = *lp_mfcCheckTime;
            l_boolResult = TRUE;
          }
        }
      }
      else
      {
        if ( *lp_mfcCheckTime == m_mfcActivationTime )
        {
          SetActive( TRUE );
          m_mfcLastActivationTime = *lp_mfcCheckTime;
          l_boolResult = TRUE;
        }
      }
    }
  }
  return l_boolResult;
}

BOOL CEEventTime::GetPereodicitySpan( CTimeSpan* lp_mfcTimeSpan )
{
  BOOL l_boolResult = FALSE;
  if ( m_intPereodicitySelection == 2 )
  {
    CTimeSpan l_mfcSpan( m_intDaysCount, 0, 0, 0 );
    *lp_mfcTimeSpan = l_mfcSpan;
    l_boolResult = TRUE;
  }
  else if ( m_intPereodicitySelection == 3 )
  {
    CTimeSpan l_mfcSpan( 0, m_intHoursCount, 0, 0 );
    *lp_mfcTimeSpan = l_mfcSpan;
    l_boolResult = TRUE;
  }
  else if ( m_intPereodicitySelection == 4 )
  {
    CTimeSpan l_mfcSpan( 0, 0, m_intMinutesCount, 0 );
    *lp_mfcTimeSpan = l_mfcSpan;
    l_boolResult = TRUE;
  }
  return l_boolResult;
}

BOOL CEEventTime::CheckForWeekDay( const CTime* lp_mfcCheckTime )
{
  BOOL l_boolResult = FALSE;
  if ( m_boolDaysOfWeekFilter )
  {
    int l_intDayOfWeek = lp_mfcCheckTime->GetDayOfWeek();
    switch ( l_intDayOfWeek )
    {
      case 1: // sunday
        l_boolResult = m_boolSunday;
        break;
      case 2: // monday
        l_boolResult = m_boolMonday;
        break;
      case 3: // tuesday
        l_boolResult = m_boolTuesday;
        break;
      case 4: // wednesday
        l_boolResult = m_boolWednesday;
        break;
      case 5: // thursday
        l_boolResult = m_boolThursday;
        break;
      case 6: // friday
        l_boolResult = m_boolFriday;
        break;
      case 7: // saturday
        l_boolResult = m_boolSaturday;
        break;
    };
  }
  else
  {
    l_boolResult = TRUE;
  }
  return l_boolResult;
}


BOOL CEEventTime::CompareTimes( const CTime* lp_mfcTimeSrc, const CTime* lp_mfcTimeDst )
{
  BOOL l_boolResult = FALSE;
  if ( m_intPereodicitySelection > 1 )
  {
    if ( lp_mfcTimeSrc->GetYear() != lp_mfcTimeDst->GetYear() )
    {
      return l_boolResult;
    }
  }
  if ( m_intPereodicitySelection != 1 )
  {
    if ( lp_mfcTimeSrc->GetMonth() != lp_mfcTimeDst->GetMonth() )
    {
      return l_boolResult;
    }
  }
  if ( lp_mfcTimeSrc->GetDay() != lp_mfcTimeDst->GetDay() )
  {
    return l_boolResult;
  }
  if ( lp_mfcTimeSrc->GetHour() != lp_mfcTimeDst->GetHour() )
  {
    return l_boolResult;
  }
  if ( lp_mfcTimeSrc->GetMinute() != lp_mfcTimeDst->GetMinute() )
  {
    return l_boolResult;
  }
  l_boolResult = TRUE;
  return l_boolResult;
}

BOOL CEEventTime::Edit( DWORD )
{
  BOOL l_boolResult = FALSE;
  CEEventTimeDlg l_mfcDiaog( this );
  if ( l_mfcDiaog.DoModal() == IDOK )
  {
    l_boolResult = TRUE;
  }
  return l_boolResult;
}
