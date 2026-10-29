// Document modified at : Wednesday, March 25, 2009 12:35:14 AM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"
#include "messages_container.h"
#include "message_dialog.h"

MessagesContainer::MessagesContainer()
{
  m_boolUpdated = TRUE;
  m_intLastIndex = 0;
}

MessagesContainer::~MessagesContainer()
{}

LPENTRY MessagesContainer::GetNew( const TYPE_ENTRY entryType )
{
  LPENTRY entryPtr = NULL;
  switch ( entryType )
  {
    case TYPE_MESSAGE:
      entryPtr = new Message;
      break;
  }
  return entryPtr;
}

void MessagesContainer::CleanUp( const LPELISTCTRL lp_mfcList )
{
  m_ceCriticalSection.Enter();

  while ( Core()->GetSystemSet()->entriesInLog < entries.GetSize())
  {
    if ( entries.GetAt( 0 )->GetListItem() != -1 )
    {
      lp_mfcList->CtrlDeleteItem( entries.GetAt( 0 ));
    }
    entries.SelfRemoveAt( 0 );
    if ( m_intLastIndex > 0 )
    {
      m_intLastIndex--;
    }
  }

  m_ceCriticalSection.Exit();
}

void MessagesContainer::AutoAdd( const LPELISTCTRL lp_mfcList )
{
  m_ceCriticalSection.Enter();

  if (( IsUpdated()) && ( m_intLastIndex < entries.GetSize()))
  {
    for ( int cnt = m_intLastIndex; cnt < entries.GetSize(); cnt++ )
    {
      if ( entries.GetAt( cnt )->GetListItem() == -1 )
      {
        lp_mfcList->CtrlAddItem( entries.GetAt( cnt ));
      }
    }
    lp_mfcList->MakeLastVisible();
    ResetUpdated();
    m_intLastIndex = entries.GetSize();
  }

  m_ceCriticalSection.Exit();
}

void MessagesContainer::AddListCtrlColumns( CEListCtrl* listCtrlPtr, const BOOL /*twoColumns */ )
{
  AbstractContainer::AddListCtrlColumns( listCtrlPtr );

  int l_intListCtrlSize;
  CRect l_mfcRect;
  listCtrlPtr->GetClientRect( l_mfcRect );
  l_intListCtrlSize = l_mfcRect.Width() / 4;

  CString l_csString;
  LVCOLUMN l_stColumn;
  l_stColumn.mask = LVCF_TEXT | LVCF_WIDTH;
  l_stColumn.cx = l_intListCtrlSize;
  Core()->GetLanguage()->GetString( 0x83, 0x00, &l_csString );
  l_stColumn.pszText = LPWSTR( LPCWSTR( l_csString ));
  listCtrlPtr->InsertColumn( 0, &l_stColumn );
  l_stColumn.cx = l_mfcRect.Width() - l_intListCtrlSize;
  Core()->GetLanguage()->GetString( 0x83, 0x01, &l_csString );
  l_stColumn.pszText = LPWSTR( LPCWSTR( l_csString ));
  listCtrlPtr->InsertColumn( 1, &l_stColumn );
}

void MessagesContainer::SetColumnsWidth( LPELISTCTRL listCtrlPtr, int l_intWidth )
{
  int l_intListCtrlSize = l_intWidth / 4;

  listCtrlPtr->SetColumnWidth( 0, l_intListCtrlSize );
  listCtrlPtr->SetColumnWidth( 1, l_intWidth - l_intListCtrlSize );
}

void MessagesContainer::AddMessage( LPCWSTR lp_strMessage, const TYPE_MESSAGE_ICON entryType )
{
  m_ceCriticalSection.Enter();

  LPMESSAGE lp_ceMessage = new Message( lp_strMessage );
  lp_ceMessage->SetIcon( entryType );
  if ( IsUpdated() == FALSE )
  {
    m_intLastIndex = entries.GetSize();
  }
  AddEntry( lp_ceMessage );

  if ( Core()->GetSystemSet()->beepOnErrors )
  {
    if ( entryType == MICON_ERROR )
    {
      if ( Core()->GetSystemSet()->beepOnSpeaker )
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

bool MessagesContainer::Save( picojson::object& entryObject, const LPSTR name )
{
  m_ceCriticalSection.Enter();
  bool result = AbstractContainer::Save( entryObject, name );
  m_ceCriticalSection.Exit();
  return result;
}
