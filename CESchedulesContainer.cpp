// Document modified at : Thursday, May 29, 2003 05:02:41 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CESchedulesContainer.cpp: implementation of the CESchedulesContainer class.
#include "stdafx.h"
#include "CESchedulesContainer.h"
#include "CEScheduleDlg.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

CESchedulesContainer::CESchedulesContainer()
{}

CESchedulesContainer::~CESchedulesContainer()
{}

LPENTRY CESchedulesContainer::GetNew( const TYPE_ENTRY l_enType )
{
  LPENTRY lp_ceEntry = NULL;
  switch ( l_enType )
  {
    case TYPE_SCHEDULE:
      lp_ceEntry = new CESchedule;
      break;
  }
  return lp_ceEntry;
}

void CESchedulesContainer::AddListCtrlColumns( LPELISTCTRL lp_ceListCtrl, const BOOL /*l_boolTwoColumns*/ )
{
  CEAbstractContainer::AddListCtrlColumns( lp_ceListCtrl );

  int l_intListCtrlSize;
  CRect l_mfcRect;
  lp_ceListCtrl->GetClientRect( l_mfcRect );
  l_intListCtrlSize = l_mfcRect.Width() / 4;
  CString l_csString;

  LVCOLUMN l_stColumn;
  l_stColumn.mask = LVCF_TEXT | LVCF_WIDTH;
  l_stColumn.cx = l_intListCtrlSize;
  Core()->GetLanguage()->GetString( 0x81, 0x00, &l_csString );
  l_stColumn.pszText = LPTSTR( LPCTSTR( l_csString ));
  lp_ceListCtrl->InsertColumn( 0, &l_stColumn );
  l_stColumn.cx = l_intListCtrlSize;
  Core()->GetLanguage()->GetString( 0x81, 0x01, &l_csString );
  l_stColumn.pszText = LPTSTR( LPCTSTR( l_csString ));
  lp_ceListCtrl->InsertColumn( 1, &l_stColumn );
  l_stColumn.cx = l_intListCtrlSize;
  Core()->GetLanguage()->GetString( 0x81, 0x02, &l_csString );
  l_stColumn.pszText = LPTSTR( LPCTSTR( l_csString ));
  lp_ceListCtrl->InsertColumn( 2, &l_stColumn );
  l_stColumn.cx = l_mfcRect.Width() - ( l_intListCtrlSize * 3 );
  Core()->GetLanguage()->GetString( 0x81, 0x03, &l_csString );
  l_stColumn.pszText = LPTSTR( LPCTSTR( l_csString ));
  lp_ceListCtrl->InsertColumn( 3, &l_stColumn );
}

void CESchedulesContainer::SetColumnsWidth( LPELISTCTRL lp_ceListCtrl, int l_intWidth )
{
  int l_intListCtrlSize = l_intWidth / 4;
  lp_ceListCtrl->SetColumnWidth( 0, l_intListCtrlSize );
  lp_ceListCtrl->SetColumnWidth( 1, l_intListCtrlSize );
  lp_ceListCtrl->SetColumnWidth( 2, l_intListCtrlSize );
  lp_ceListCtrl->SetColumnWidth( 3, l_intWidth - ( l_intListCtrlSize * 3 ));
}

/*LPENTRY CESchedulesContainer::AddNewEntry()
{
  LPSCHEDULE lp_ceSchedule = NULL;
  lp_ceSchedule = new CESchedule;
  if ( EditEntry( lp_ceSchedule ))
  {
    AddEntry( lp_ceSchedule );
  }
  else
  {
    delete lp_ceSchedule;
    lp_ceSchedule = NULL;
  }
  return lp_ceSchedule;
}*/



void CESchedulesContainer::Check( const LPTIME lp_mfcTime )
{
  LPSCHEDULE lp_ceSchedule;
  lp_ceSchedule = dynamic_cast< LPSCHEDULE >( GetFirstEntry());
  while ( lp_ceSchedule != NULL )
  {
    if ( lp_ceSchedule->IsActive())
    {
      if ( lp_ceSchedule->Check( lp_mfcTime ))
      {
        if ( lp_ceSchedule->IsDeleteAfterEvent())
        {
          if ( AfxGetMainWnd()->SendMessage( MSG_MESSAGE_DELETE_ENRTY, 0, LPARAM( lp_ceSchedule )) == 1 )
          {
            GetBackIterator();
          }
        }
      }
    }
    lp_ceSchedule = dynamic_cast< LPSCHEDULE >( GetNextEntry());
  }
}

BOOL CESchedulesContainer::IsActive( const LPELISTCTRL lp_ceListCtrl )
{
  BOOL l_boolResult = FALSE;
  LPSCHEDULE lp_ceEntry = dynamic_cast< LPSCHEDULE >( GetEntryFromList( lp_ceListCtrl ));
  if ( lp_ceEntry != NULL )
  {
    l_boolResult = lp_ceEntry->IsActive();
  }
  return l_boolResult;
}


