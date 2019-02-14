// Document modified at : Thursday, May 13, 2010 9:14:32 PM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"
#include "schedule.h"
#include "schedule_dialog.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

#define SCHEDULE_VERSION 1

Schedule::Schedule() : Entry( TYPE_SCHEDULE )
{
  SetActive( TRUE );
  SetDeleteAfterEvent( FALSE );
  SetVersion( SCHEDULE_VERSION );
}

Schedule::~Schedule()
{}

LPENTRY Schedule::GetNewCopy()
{
  Schedule* entryPtr = new Schedule;
  *entryPtr = *this;
  return entryPtr;
}

bool Schedule::Save( picojson::object& entryObject )
{
  Entry::Save( entryObject, ( ENTRY_FIELDS )( FIELD_ALIAS | FIELD_ACTIVE | FIELD_INFO ) );

  entryObject[ "last_activation_time" ] = picojson::value(( int64_t )lastActivationTime.GetInMinutes());
  entryObject[ "delete_after_event" ] = picojson::value( m_boolDeleteAfterEvent ? true : false );

  m_ceActions.Save( entryObject, "actions" );
  m_ceEvents.Save( entryObject, "events" );

  return true;
}

bool Schedule::Load( picojson::object& entryObject )
{
  Entry::Load( entryObject );

  lastActivationTime.SetFromMinutes( picojson::getInt64( entryObject, "last_activation_time", 0 ));
  m_boolDeleteAfterEvent = ( BOOL )picojson::getBool( entryObject, "delete_after_event", false );

  m_ceActions.Load( entryObject, "actions" );
  m_ceEvents.Load( entryObject, "events" );

  return true;
}

LPACTIONSCONTAINER Schedule::GetActions()
{
  return &m_ceActions;
}

LPEVENTSCONTAINER Schedule::GetEvents()
{
  return &m_ceEvents;
}

int Schedule::GetImage()
{
  if ( IsActive())
  {
    return ICON_SCHEDULE;
  }
  else
  {
    return ICON_SCHEDULE_GRAY;
  }
}

BOOL Schedule::GetListDispInfo( LVITEM* listItemPtr )
{
  BOOL result = FALSE;
  if ( listItemPtr->mask & LVIF_TEXT )
  {
    switch ( listItemPtr->iSubItem )
    {
      case 0:		// Title
        listItemPtr->pszText = LPTSTR( LPCTSTR( m_csAlias ));
        break;
      case 1:		// Actions
        listItemPtr->pszText = LPTSTR( m_ceActions.GetEntrysNamesList());
        break;
      case 2:		// Events
        listItemPtr->pszText = LPTSTR( m_ceEvents.GetEntrysNamesList());
        break;
      case 3:
        listItemPtr->pszText = LPTSTR( LPCTSTR( m_csInfo ));
    }
  }
  if ( listItemPtr->mask & LVIF_IMAGE )
  {
    listItemPtr->iImage = GetImage();
  }
  return result;
}

BOOL Schedule::Check( const EVENT_DATA& eventData )
{
  triggerResult.Reset();
  BOOL result = m_ceEvents.Check( eventData, triggerResult );
  if ( result )
  {
    // start action if any event match
    StartActions();
  }
  return result;
}

void  Schedule::StartActions()
{
  if ( IsActive())
  {
    lastActivationTime = triggerResult.time;
    SYSTEMTIME st( lastActivationTime.ToSystemTime());
    CEHelper::GetTimeDateFormat( &st, NULL, NULL, &m_csInfo, LOCALE_SSHORTDATE, FALSE );
    Core()->GetJobs()->StartNew( this );
  }
}

EVENT_RESULT Schedule::GetEventResult() const
{
  return triggerResult;
}

BOOL Schedule::Edit( DWORD )
{
  BOOL result = FALSE;
  ScheduleDialog l_mfcDiaog( this );
  if ( l_mfcDiaog.DoModal() == IDOK )
  {
    result = TRUE;
  }
  return result;
}
