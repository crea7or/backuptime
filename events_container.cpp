// Document modified at : Sunday, January 12, 2003 01:55:23 AM , by user : Pavel Sokolov , from computer : CREA7OR
// CEEventsContainer.cpp: implementation of the CEEventsContainer class.
#include "stdafx.h"
#include "events_container.h"
#include "event_time_dialog.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

EventsContainer::EventsContainer()
{}

EventsContainer::~EventsContainer()
{}

LPENTRY EventsContainer::GetNew( const TYPE_ENTRY l_enType )
{
  LPENTRY entryPtr = NULL;
  switch ( l_enType )
  {
    case TYPE_EVENT_SYSTEM:
      entryPtr = new EventSystem;
      break;
    case TYPE_EVENT_TIME:
      entryPtr = new EventTime;
      break;
    case TYPE_EVENT_DEVICE:
      entryPtr = new EventTime;
      break;
  }
  return entryPtr;
}

void EventsContainer::AddListCtrlColumns( CEListCtrl* listCtrlPtr, const BOOL twoColumns )
{
  AbstractContainer::AddListCtrlColumns( listCtrlPtr );
  int l_intListCtrlSize;
  CRect l_mfcRect;
  listCtrlPtr->GetClientRect( l_mfcRect );
  if ( twoColumns )
  {
    l_intListCtrlSize = l_mfcRect.Width() / 3;
  }
  else
  {
    l_intListCtrlSize = l_mfcRect.Width() / 4;
  }
  CString l_csString;
  LVCOLUMN l_stColumn;
  l_stColumn.mask = LVCF_TEXT | LVCF_WIDTH;
  l_stColumn.cx = l_intListCtrlSize;
  Core()->GetLanguage()->GetString( 0x84, 0x00, &l_csString );
  l_stColumn.pszText = LPTSTR( LPCTSTR( l_csString ));
  listCtrlPtr->InsertColumn( 0, &l_stColumn );
  if ( !twoColumns )
  {
    l_stColumn.cx = l_intListCtrlSize;
  }
  else
  {
    l_stColumn.cx = l_mfcRect.Width() - l_intListCtrlSize;
  }
  Core()->GetLanguage()->GetString( 0x84, 0x01, &l_csString );
  l_stColumn.pszText = LPTSTR( LPCTSTR( l_csString ));
  listCtrlPtr->InsertColumn( 1, &l_stColumn );
  if ( !twoColumns )
  {
    l_stColumn.cx = l_mfcRect.Width() - ( l_intListCtrlSize * 2 );
    Core()->GetLanguage()->GetString( 0x84, 0x02, &l_csString );
    l_stColumn.pszText = LPTSTR( LPCTSTR( l_csString ));
    listCtrlPtr->InsertColumn( 2, &l_stColumn );
  }
}

void EventsContainer::SetColumnsWidth( LPELISTCTRL listCtrlPtr, int l_intWidth )
{
  int listCtrlSize = l_intWidth / 3;
  listCtrlPtr->SetColumnWidth( 0, listCtrlSize );
  listCtrlPtr->SetColumnWidth( 1, l_intWidth - listCtrlSize );
}

void EventsContainer::Check( const LPTIME lp_mfcTime )
{
  LPEVENT eventPtr;
  eventPtr = dynamic_cast< LPEVENT >( GetFirstEntry());
  while ( eventPtr != NULL )
  {
    if ( eventPtr->GetType() == TYPE_EVENT_TIME )
    {
      eventPtr->Check( lp_mfcTime );
    }
    eventPtr = dynamic_cast< LPEVENT >( GetNextEntry());
  }
}

BOOL EventsContainer::Check( const EVENT_DATA* dataPtr )
{
  BOOL result = FALSE;
  LPEVENT eventPtr = dynamic_cast< LPEVENT >( GetFirstEntry() );
  while ( eventPtr != NULL )
  {
    if ( eventPtr->GetType() == dataPtr->type )
    {
      result = eventPtr->Check( dataPtr );
      if ( result )
      {
        // event triggered
        break;
      }
    }
    eventPtr = dynamic_cast< LPEVENT >( GetNextEntry());
  }
  return result;
}
