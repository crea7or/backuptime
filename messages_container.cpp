// Document modified at : Wednesday, March 25, 2009 12:35:14 AM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"
#include <algorithm>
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
  std::lock_guard<std::recursive_mutex> lock(mutex_);

  const int limit = std::max(0, Core()->GetSystemSet()->entriesInLog);
  const int removed = std::max(0, GetEntriesCount() - limit);
  for (int i = 0; i < removed; ++i) {
    if (entries[i]->GetListItem() != -1) {
      lp_mfcList->CtrlDeleteItem(entries[i].get());
    }
  }
  entries.erase(entries.begin(), entries.begin() + removed);
  m_intLastIndex = std::max(0, m_intLastIndex - removed);
  entry_iterator_ = entry_iterator_ > static_cast<size_t>(removed) ? entry_iterator_ - removed : 0;


}

void MessagesContainer::AutoAdd( const LPELISTCTRL lp_mfcList )
{
  std::lock_guard<std::recursive_mutex> lock(mutex_);

  if (( IsUpdated()) && ( m_intLastIndex < GetEntriesCount()))
  {
    for ( int cnt = m_intLastIndex; cnt < GetEntriesCount(); cnt++ )
    {
      if ( entries[cnt].get()->GetListItem() == -1 )
      {
        lp_mfcList->CtrlAddItem( entries[cnt].get());
      }
    }
    lp_mfcList->MakeLastVisible();
    ResetUpdated();
    m_intLastIndex = GetEntriesCount();
  }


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
  std::lock_guard<std::recursive_mutex> lock(mutex_);

  LPMESSAGE lp_ceMessage = new Message( lp_strMessage );
  lp_ceMessage->SetIcon( entryType );
  if ( IsUpdated() == FALSE )
  {
    m_intLastIndex = GetEntriesCount();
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

}
