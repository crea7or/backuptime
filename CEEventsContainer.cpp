// Document modified at : Sunday, January 12, 2003 01:55:23 AM , by user : Pavel Sokolov , from computer : CREA7OR
// CEEventsContainer.cpp: implementation of the CEEventsContainer class.
#include "stdafx.h"
#include "CEEventsContainer.h"
#include "CEEventTimeDlg.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

CEEventsContainer::CEEventsContainer() : CEAbstractContainer( "events" )
{}

CEEventsContainer::~CEEventsContainer()
{}

LPENTRY CEEventsContainer::GetNew( const TYPE_ENTRY l_enType )
{
  LPENTRY lp_ceEntry = NULL;
  switch ( l_enType )
  {
    case TYPE_EVENT_SYSTEM:
      lp_ceEntry = new CEEventSystem;
      break;
    case TYPE_EVENT_TIME:
      lp_ceEntry = new CEEventTime;
      break;
  }
  return lp_ceEntry;
}

void CEEventsContainer::AddListCtrlColumns( CEListCtrl* lp_ceListCtrl, const BOOL l_boolTwoColumns )
{
  CEAbstractContainer::AddListCtrlColumns( lp_ceListCtrl );
  int l_intListCtrlSize;
  CRect l_mfcRect;
  lp_ceListCtrl->GetClientRect( l_mfcRect );
  if ( l_boolTwoColumns )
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
  l_stColumn.pszText = LPTSTR( LPCTSTR( l_csString ) );
  lp_ceListCtrl->InsertColumn( 0, &l_stColumn );
  if ( !l_boolTwoColumns )
  {
    l_stColumn.cx = l_intListCtrlSize;
  }
  else
  {
    l_stColumn.cx = l_mfcRect.Width() - l_intListCtrlSize;
  }
  Core()->GetLanguage()->GetString( 0x84, 0x01, &l_csString );
  l_stColumn.pszText = LPTSTR( LPCTSTR( l_csString ) );
  lp_ceListCtrl->InsertColumn( 1, &l_stColumn );
  if ( !l_boolTwoColumns )
  {
    l_stColumn.cx = l_mfcRect.Width() - ( l_intListCtrlSize * 2 );
    Core()->GetLanguage()->GetString( 0x84, 0x02, &l_csString );
    l_stColumn.pszText = LPTSTR( LPCTSTR( l_csString ) );
    lp_ceListCtrl->InsertColumn( 2, &l_stColumn );
  }
}

void CEEventsContainer::SetColumnsWidth( LPELISTCTRL lp_ceListCtrl, int l_intWidth )
{
  int l_intListCtrlSize;
  l_intListCtrlSize = l_intWidth / 3;
  lp_ceListCtrl->SetColumnWidth( 0, l_intListCtrlSize );
  lp_ceListCtrl->SetColumnWidth( 1, l_intWidth - l_intListCtrlSize );
}

void CEEventsContainer::Check( const LPTIME lp_mfcTime )
{
  LPEVENT lp_ceEvent;
  lp_ceEvent = dynamic_cast< LPEVENT >( GetFirstEntry() );
  while ( lp_ceEvent != NULL )
  {
    if ( lp_ceEvent->GetType() == TYPE_EVENT_TIME )
    {
      lp_ceEvent->Check( lp_mfcTime );
    }
    lp_ceEvent = dynamic_cast< LPEVENT >( GetNextEntry() );
  }
}