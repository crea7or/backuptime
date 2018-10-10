// Document modified at : Thursday, May 13, 2010 9:14:32 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CESchedule.cpp: implementation of the CESchedule class.
#include "stdafx.h"
#include "CESchedule.h"
#include "CEScheduleDlg.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

#define SCHEDULE_VERSION 1

CESchedule::CESchedule() : CEEntry( TYPE_SCHEDULE )
{
  SetActive( TRUE );
  SetDeleteAfterEvent( FALSE );
  SetVersion( SCHEDULE_VERSION );
}

CESchedule::~CESchedule()
{}

LPENTRY CESchedule::GetNewCopy()
{
  CESchedule* lp_ceEntry = new CESchedule;
  *lp_ceEntry = *this;
  return lp_ceEntry;
}

BOOL CESchedule::Serialize( CArchive* lp_mfcArchive )
{
  BOOL l_boolResult = TRUE;
  CEEntry::Serialize( lp_mfcArchive );

  if ( lp_mfcArchive->IsStoring())
  {
    *lp_mfcArchive << m_mfcLastActivationTime;
    *lp_mfcArchive << m_boolDeleteAfterEvent;
  }
  else
  {
    *lp_mfcArchive >> m_mfcLastActivationTime;
    if ( GetVersion() > 0 )
    {
      *lp_mfcArchive >> m_boolDeleteAfterEvent;
    }
    SetVersion( SCHEDULE_VERSION );
  }

  m_ceActions.Serialize( lp_mfcArchive );
  m_ceEvents.Serialize( lp_mfcArchive );

  return l_boolResult;
}


LPACTIONSCONTAINER CESchedule::GetActions()
{
  return &m_ceActions;
}

LPEVENTSCONTAINER CESchedule::GetEvents()
{
  return &m_ceEvents;
}

int CESchedule::GetImage()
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

BOOL CESchedule::GetListDispInfo( LVITEM* lp_mfcListItem )
{
  BOOL l_boolResult = FALSE;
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
  return l_boolResult;
}


BOOL CESchedule::Check( const LPTIME lp_mfcTime )
{
  BOOL l_boolResult = FALSE;
  CString l_csText, l_csMessage;
  m_ceEvents.Check( lp_mfcTime );
  LPEVENT lp_ceEvent;
  lp_ceEvent = dynamic_cast< LPEVENT >( m_ceEvents.GetFirstEntry());
  while ( lp_ceEvent != NULL )
  {
    if ( lp_ceEvent != NULL )
    {
      if ( lp_ceEvent->IsActive())
      {
        Core()->GetLanguage()->GetString( 0x00, 0x0F, &l_csText );
        l_csMessage.Format( l_csText, GetAlias());
        Core()->GetMessages()->AddMessage( l_csMessage, MICON_WARNING );
        StartActions();
        l_boolResult = TRUE;
        break;
      }
    }
    lp_ceEvent = dynamic_cast< LPEVENT >( m_ceEvents.GetNextEntry());
  };
  return l_boolResult;
}

void  CESchedule::StartActions()
{
  if ( IsActive())
  {
    m_mfcLastActivationTime = CTime::GetCurrentTime();
    //		m_csInfo = m_mfcLastActivationTime.Format("%c");// %H:%M:%S");
    CEHelper::GetTDFormat( &m_mfcLastActivationTime, &m_csInfo, TRUE );


    //m_dwordTicks = GetTickCount();
    Core()->GetWorks()->StartNew( this );
  }
}

BOOL CESchedule::Edit( DWORD /*l_dwordValue*/ )
{
  BOOL l_boolResult = FALSE;
  CEScheduleDlg l_mfcDiaog( this );
  if ( l_mfcDiaog.DoModal() == IDOK )
  {
    l_boolResult = TRUE;
  }
  return l_boolResult;
}