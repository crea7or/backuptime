// Document modified at : Wednesday, March 25, 2009 12:35:14 AM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"

#include "messages_container.h"

#include <algorithm>

#include "message_dialog.h"

MessagesContainer::MessagesContainer() {
  updated_ = TRUE;
  last_index_ = 0;
}

MessagesContainer::~MessagesContainer() {
}

EntryPointer MessagesContainer::GetNew(const EntryType entry_type) {
  EntryPointer entry = NULL;
  switch (entry_type) {
    case TYPE_MESSAGE:
      entry = new Message;
      break;
  }
  return entry;
}

void MessagesContainer::CleanUp(const CEListCtrlPointer list) {
  std::lock_guard<std::recursive_mutex> lock(mutex_);

  const int limit = std::max(0, Core()->GetSystemSet()->entries_in_log_);
  const int removed = std::max(0, GetEntriesCount() - limit);
  for (int i = 0; i < removed; ++i) {
    if (entries_[i]->GetListItem() != -1) {
      list->CtrlDeleteItem(entries_[i].get());
    }
  }
  entries_.erase(entries_.begin(), entries_.begin() + removed);
  last_index_ = std::max(0, last_index_ - removed);
  entry_iterator_ = entry_iterator_ > static_cast<size_t>(removed) ? entry_iterator_ - removed : 0;
}

void MessagesContainer::AutoAdd(const CEListCtrlPointer list) {
  std::lock_guard<std::recursive_mutex> lock(mutex_);

  if ((IsUpdated()) && (last_index_ < GetEntriesCount())) {
    for (int cnt = last_index_; cnt < GetEntriesCount(); cnt++) {
      if (entries_[cnt].get()->GetListItem() == -1) {
        list->CtrlAddItem(entries_[cnt].get());
      }
    }
    list->MakeLastVisible();
    ResetUpdated();
    last_index_ = GetEntriesCount();
  }
}

void MessagesContainer::AddListCtrlColumns(CEListCtrl* list_ctrl, const BOOL /*twoColumns */) {
  AbstractContainer::AddListCtrlColumns(list_ctrl);

  int list_ctrl_size;
  CRect rect;
  list_ctrl->GetClientRect(rect);
  list_ctrl_size = rect.Width() / 4;

  CString text;
  LVCOLUMN column;
  column.mask = LVCF_TEXT | LVCF_WIDTH;
  column.cx = list_ctrl_size;
  Core()->GetLanguage()->GetString(LNG_MESSAGE_COLUMNS_MESSAGE_TIME, &text);
  column.pszText = LPWSTR(LPCWSTR(text));
  list_ctrl->InsertColumn(0, &column);
  column.cx = rect.Width() - list_ctrl_size;
  Core()->GetLanguage()->GetString(LNG_MESSAGE_COLUMNS_MESSAGE_TEXT, &text);
  column.pszText = LPWSTR(LPCWSTR(text));
  list_ctrl->InsertColumn(1, &column);
}

void MessagesContainer::SetColumnsWidth(CEListCtrlPointer list_ctrl, int width) {
  int list_ctrl_size = width / 4;

  list_ctrl->SetColumnWidth(0, list_ctrl_size);
  list_ctrl->SetColumnWidth(1, width - list_ctrl_size);
}

void MessagesContainer::AddMessage(LPCWSTR message_text, const MessageIconType entry_type) {
  std::lock_guard<std::recursive_mutex> lock(mutex_);

  MessagePointer message_entry = new Message(message_text);
  message_entry->SetIcon(entry_type);
  if (IsUpdated() == FALSE) {
    last_index_ = GetEntriesCount();
  }
  AddEntry(message_entry);

  if (Core()->GetSystemSet()->beep_on_errors_) {
    if (entry_type == MICON_ERROR) {
      if (Core()->GetSystemSet()->beep_on_speaker_) {
        CEHelper::PlayBeep();
      } else {
        MessageBeep(MB_ICONEXCLAMATION);
      }
    }
  }

  updated_ = TRUE;
}
