// Document modified at : Sunday, May 16, 2010 3:54:48 AM , by user : Pavel Sokolov , from computer : CREA7OR
// CEActionsContainer.cpp: implementation of the CEActionsContainer class.
#include "stdafx.h"
#include "CEActionsContainer.h"

#include "CESchedule.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

CEActionsContainer::CEActionsContainer() : CEAbstractContainer( "actions" )
{
  m_boolUserAccess = FALSE;
}

CEActionsContainer::~CEActionsContainer()
{}

CEActionsContainer& CEActionsContainer::operator=( const CEActionsContainer& actionObjectsContainer )
{
  CEAbstractContainer::operator =( actionObjectsContainer );
  return *this;
}

CEActionsContainer::CEActionsContainer( const CEActionsContainer &actionObjectsContainer )
{
  *this = actionObjectsContainer;
}

LPENTRY CEActionsContainer::GetNew( const TYPE_ENTRY l_enType )
{
  LPENTRY entryPtr = NULL;
  switch ( l_enType )
  {
    case TYPE_ACTION_COPY:
      entryPtr = new CEActionCopy;
      break;
    case TYPE_ACTION_EXECUTE:
      entryPtr = new CEActionExecute;
      break;
    case TYPE_ACTION_SHOWMESSAGE:
      entryPtr = new CEActionShowMessage;
      break;
    case TYPE_ACTION_PLAYSOUND:
      entryPtr = new CEActionPlaySound;
      break;
    case TYPE_ACTION_PAUSE:
      entryPtr = new CEActionPause;
      break;
    case TYPE_ACTION_7ZIP:
      entryPtr = new CEAction7Zip;
      break;
    case TYPE_ACTION_DELETE:
      entryPtr = new CEActionDelete;
      break;
    case TYPE_ACTION_POWER:
      entryPtr = new CEActionPower;
      break;
  }
  return entryPtr;
}

void CEActionsContainer::AddListCtrlColumns( CEListCtrl* lp_ceListCtrl, const BOOL l_boolTwoColumns )
{
  CEAbstractContainer::AddListCtrlColumns( lp_ceListCtrl, l_boolTwoColumns );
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
  Core()->GetLanguage()->GetString( 0x82, 0x00, &l_csString );
  l_stColumn.pszText = LPTSTR( LPCTSTR( l_csString ) );
  lp_ceListCtrl->InsertColumn( 0, &l_stColumn );

  l_stColumn.cx = l_mfcRect.Width() - l_intListCtrlSize;
  Core()->GetLanguage()->GetString( 0x82, 0x01, &l_csString );
  l_stColumn.pszText = LPTSTR( LPCTSTR( l_csString ) );
  lp_ceListCtrl->InsertColumn( 1, &l_stColumn );
}

void CEActionsContainer::SetColumnsWidth( LPELISTCTRL lp_ceListCtrl, int l_intWidth )
{
  int l_intListCtrlSize;
  if ( m_boolTwoColumns )
  {
    l_intListCtrlSize = l_intWidth / 3;
  }
  else
  {
    l_intListCtrlSize = l_intWidth / 4;
  }

  lp_ceListCtrl->SetColumnWidth( 0, l_intListCtrlSize );
  lp_ceListCtrl->SetColumnWidth( 1, l_intWidth - l_intListCtrlSize );

}

void CEActionsContainer::MoveUpAction( const LPELISTCTRL lp_ceListCtrl )
{
  LPENTRY entryPtr = GetEntryFromList( lp_ceListCtrl );
  if ( entryPtr != NULL )
  {
    if ( m_caEntrys.MoveUp( entryPtr ) > 0 )
    {
      lp_ceListCtrl->CtrlMoveUpItem( entryPtr );
    }
  }
}

void CEActionsContainer::StartActions( LPCTSTR lp_strName )
{
  LPACTION lp_ceAction;
  CString l_csString, l_csTemp, l_csTempT;

  Core()->GetLanguage()->GetString( 0x00, 0x10, &l_csTemp );
  l_csString.Format( l_csTemp, lp_strName );
  Core()->GetMessages()->AddMessage( l_csString, MICON_WARNING );

  CEMMtimer l_ceTimer;
  l_ceTimer.StartTimer();

  m_dwordScheduleTime = l_ceTimer.GetTime();

  lp_ceAction = dynamic_cast< LPACTION >( GetFirstEntry() );
  TYPE_MESSAGE_ICON l_enType = MICON_WARNING;
  while ( lp_ceAction != NULL )
  {

    m_dwordActionTime = l_ceTimer.GetTime();

    if ( lp_ceAction->StartAction() )
    {
      Core()->GetLanguage()->GetString( 0x00, 0x14, &l_csTemp );
    }
    else
    {
      l_enType = MICON_ERROR;
      Core()->GetLanguage()->GetString( 0x00, 0x15, &l_csTemp );
    }
    l_csString.Format( l_csTemp, lp_strName, lp_ceAction->GetAlias() );
    Core()->GetMessages()->AddMessage( l_csString, l_enType );

    m_dwordActionTime = l_ceTimer.GetTime() - m_dwordActionTime;
    Core()->GetLanguage()->GetString( 0x00, 0x2B, &l_csTemp );
    CEHelper::MakeTimeSizeString( &l_csTempT, m_dwordActionTime );
    l_csString.Format( l_csTemp, lp_ceAction->GetAlias(), l_csTempT );
    Core()->GetMessages()->AddMessage( l_csString, MICON_INFO );

    lp_ceAction = dynamic_cast< LPACTION >( GetNextEntry() );
  };

  m_dwordScheduleTime = l_ceTimer.GetTime() - m_dwordScheduleTime;

  Core()->GetLanguage()->GetString( 0x00, 0x2C, &l_csTemp );
  CEHelper::MakeTimeSizeString( &l_csTempT, m_dwordScheduleTime );
  l_csString.Format( l_csTemp, lp_strName, l_csTempT );
  Core()->GetMessages()->AddMessage( l_csString, MICON_INFO );

  l_ceTimer.StopTimer();


  Core()->GetLanguage()->GetString( 0x00, 0x11, &l_csTemp );
  l_csString.Format( l_csTemp, lp_strName );
  Core()->GetMessages()->AddMessage( l_csString, MICON_WARNING );
}
