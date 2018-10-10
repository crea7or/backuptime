// Document modified at : Wednesday, March 25, 2009 12:35:14 AM , by user : Pavel Sokolov , from computer : CREA7OR
// CEMessagesContainer.cpp: implementation of the CEMessagesContainer class.
#include "stdafx.h"
#include "CEMessagesContainer.h"
#include "CEMessageDlg.h"

CEMessagesContainer::CEMessagesContainer()
{
  m_boolUpdated = TRUE;
  m_intLastIndex = 0;
}

CEMessagesContainer::~CEMessagesContainer()
{}

LPENTRY CEMessagesContainer::GetNew( const TYPE_ENTRY l_enType )
{
  LPENTRY lp_ceEntry = NULL;
  switch ( l_enType )
  {
    case TYPE_MESSAGE:
      lp_ceEntry = new CEMessage;
      break;
  }
  return lp_ceEntry;
}


void CEMessagesContainer::CleanUp( const LPELISTCTRL lp_mfcList )
{
  m_ceCriticalSection.Enter();

  while ( Core()->GetSystemSet()->m_intEntriesInTheLog < m_caEntrys.GetSize())
  {
    if ( m_caEntrys.GetAt( 0 )->GetListItem() != -1 )
    {
      lp_mfcList->CtrlDeleteItem( m_caEntrys.GetAt( 0 ));
    }
    m_caEntrys.SelfRemoveAt( 0 );
    if ( m_intLastIndex > 0 )
    {
      m_intLastIndex--;
    }
  }

  m_ceCriticalSection.Exit();
}


void CEMessagesContainer::AutoAdd( const LPELISTCTRL lp_mfcList )
{
  m_ceCriticalSection.Enter();

  if (( IsUpdated()) && ( m_intLastIndex < m_caEntrys.GetSize()))
  {
    for ( int l_intCnt = m_intLastIndex; l_intCnt < m_caEntrys.GetSize(); l_intCnt++ )
    {
      if ( m_caEntrys.GetAt( l_intCnt )->GetListItem() == -1 )
      {
        lp_mfcList->CtrlAddItem( m_caEntrys.GetAt( l_intCnt ));
      }
    }
    lp_mfcList->MakeLastVisible();
    ResetUpdated();
    m_intLastIndex = m_caEntrys.GetSize();
  }

  m_ceCriticalSection.Exit();
}


void CEMessagesContainer::AddListCtrlColumns( CEListCtrl* lp_ceListCtrl, const BOOL /*l_boolTwoColumns */ )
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
  Core()->GetLanguage()->GetString( 0x83, 0x00, &l_csString );
  l_stColumn.pszText = LPTSTR( LPCTSTR( l_csString ));
  lp_ceListCtrl->InsertColumn( 0, &l_stColumn );
  l_stColumn.cx = l_mfcRect.Width() - l_intListCtrlSize;
  Core()->GetLanguage()->GetString( 0x83, 0x01, &l_csString );
  l_stColumn.pszText = LPTSTR( LPCTSTR( l_csString ));
  lp_ceListCtrl->InsertColumn( 1, &l_stColumn );
}

void CEMessagesContainer::SetColumnsWidth( LPELISTCTRL lp_ceListCtrl, int l_intWidth )
{
  int l_intListCtrlSize = l_intWidth / 4;

  lp_ceListCtrl->SetColumnWidth( 0, l_intListCtrlSize );
  lp_ceListCtrl->SetColumnWidth( 1, l_intWidth - l_intListCtrlSize );

}

void CEMessagesContainer::AddMessage( LPCTSTR lp_strMessage, const TYPE_MESSAGE_ICON l_enType )
{
  m_ceCriticalSection.Enter();

  //	if (( Core()->GetSystemSet()->m_intEntriesInTheLog + 256 ) < m_caEntrys.GetSize())
  //	{
  /*
      while( Core()->GetSystemSet()->m_intEntriesInTheLog < m_caEntrys.GetSize())
      {
        if ( Core()->GetLogControl() != NULL )
        {
          Core()->GetLogControl()->CtrlDeleteItem( m_caEntrys.GetAt( 0 ));
        }
        m_caEntrys.SelfRemoveAt( 0 );
      }

      if (( Core()->GetLogControl() != NULL ) && ( l_boolSectionUsed == TRUE ))
      {
        Core()->GetLogControl()->m_ceSection.Exit();
      }
  //	}
  */

  LPMESSAGE lp_ceMessage = new CEMessage( lp_strMessage );
  lp_ceMessage->SetIcon( l_enType );
  if ( IsUpdated() == FALSE )
  {
    m_intLastIndex = m_caEntrys.GetSize();
  }
  AddEntry( lp_ceMessage );
  /*
    if ( Core()->GetLogControl() != NULL )
    {
      Core()->GetLogControl()->CtrlAddItem( lp_ceMessage );
      Core()->GetLogControl()->MakeLastVisible();
    }
  */
  if ( Core()->GetSystemSet()->m_boolBeepOnError )
  {
    if ( l_enType == MICON_ERROR )
    {
      if ( Core()->GetSystemSet()->m_boolBeepOnSpeaker )
      {
        CEHelper::PlayBeep();
      }
      else
      {
        MessageBeep( MB_ICONEXCLAMATION );
      }
    }
  }

  m_boolUpdated = TRUE;

  m_ceCriticalSection.Exit();
}

