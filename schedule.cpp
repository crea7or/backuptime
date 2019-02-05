// Document modified at : Thursday, May 13, 2010 9:14:32 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CESchedule.cpp: implementation of the CESchedule class.
#include "stdafx.h"
#include "schedule.h"
#include "CEScheduleDlg.h"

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

BOOL Schedule::Serialize( CArchive* mfcArchivePtr )
{
  BOOL result = TRUE;
  Entry::Serialize( mfcArchivePtr );

  if ( mfcArchivePtr->IsStoring() == FALSE )
  {
    *mfcArchivePtr >> m_mfcLastActivationTime;
    if ( GetVersion() > 0 )
    {
      *mfcArchivePtr >> m_boolDeleteAfterEvent;
    }
    SetVersion( SCHEDULE_VERSION );
  }

  m_ceActions.Serialize( mfcArchivePtr );
  m_ceEvents.Serialize( mfcArchivePtr );

  return result;
}

bool Schedule::Save( picojson::object& entryObject )
{
  Entry::Save( entryObject, ( ENTRY_FIELDS )( FIELD_ALIAS | FIELD_ACTIVE ) );

  entryObject[ "last_activation_time" ] = picojson::value(( int64_t )m_mfcLastActivationTime.GetTime());
  entryObject[ "delete_after_event" ] = picojson::value( m_boolDeleteAfterEvent ? true : false );

  m_ceActions.Save( entryObject, "actions" );
  m_ceEvents.Save( entryObject, "events" );

  return true;
}

bool Schedule::Load( picojson::object& entryObject )
{
  Entry::Load( entryObject );

  m_mfcLastActivationTime = ( __time64_t )picojson::getInt64( entryObject, "last_activation_time", 0 );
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

BOOL Schedule::GetListDispInfo( LVITEM* lp_mfcListItem )
{
  BOOL result = FALSE;
  if ( lp_mfcListItem->mask & LVIF_TEXT )
  {
    switch ( lp_mfcListItem->iSubItem )
    {
      case 0:		// Title
        lp_mfcListItem->pszText = LPTSTR( LPCTSTR( m_csAlias ));
        break;
      case 1:		// Actions
        lp_mfcListItem->pszText = LPTSTR( m_ceActions.GetEntrysNamesList());
        break;
      case 2:		// Events
        lp_mfcListItem->pszText = LPTSTR( m_ceEvents.GetEntrysNamesList());
        break;
      case 3:
        lp_mfcListItem->pszText = LPTSTR( LPCTSTR( m_csInfo ));
    }
  }
  if ( lp_mfcListItem->mask & LVIF_IMAGE )
  {
    lp_mfcListItem->iImage = GetImage();
  }
  return result;
}

BOOL Schedule::Check( const LPTIME lp_mfcTime )
{
  BOOL result = FALSE;
  CString l_csText, l_csMessage;
  m_ceEvents.Check( lp_mfcTime );
  LPEVENT eventPtr;
  eventPtr = dynamic_cast< LPEVENT >( m_ceEvents.GetFirstEntry());
  while ( eventPtr != NULL )
  {
    if ( eventPtr != NULL )
    {
      if ( eventPtr->IsActive())
      {
        Core()->GetLanguage()->GetString( 0x00, 0x0F, &l_csText );
        l_csMessage.Format( l_csText, GetAlias());
        Core()->GetMessages()->AddMessage( l_csMessage, MICON_WARNING );
        StartActions();
        result = TRUE;
        break;
      }
    }
    eventPtr = dynamic_cast< LPEVENT >( m_ceEvents.GetNextEntry());
  };
  return result;
}

BOOL Schedule::Check( const EVENT_DATA* dataPtr )
{
  BOOL result = m_ceEvents.Check( dataPtr );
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
    m_mfcLastActivationTime = CTime::GetCurrentTime();
    CEHelper::GetTDFormat( &m_mfcLastActivationTime, &m_csInfo, TRUE );
    Core()->GetWorks()->StartNew( this );
  }
}

BOOL Schedule::Edit( DWORD )
{
  BOOL result = FALSE;
  CEScheduleDlg l_mfcDiaog( this );
  if ( l_mfcDiaog.DoModal() == IDOK )
  {
    result = TRUE;
  }
  return result;
}
