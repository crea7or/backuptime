// Document modified at : Wednesday, March 25, 2009 12:33:10 AM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include <mutex>

#include "abstract_container.h"
#include "message.h"

class MessagesContainer : public AbstractContainer {
 public:

  MessagesContainer();
  ~MessagesContainer() override;

  void AddMessage(LPCWSTR message_text, const MessageIconType entry_type = MICON_INFO);
  void AddListCtrlColumns(CEListCtrl* list_ctrl, const BOOL two_columns = TRUE) override;
  void SetColumnsWidth(CEListCtrlPointer, int = 0) override;
  EntryPointer GetNew(const EntryType) override;

  std::recursive_mutex* GetCriticalSection() {
    return &mutex_;
  }

  void CleanUp(const CEListCtrlPointer);
  void AutoAdd(const CEListCtrlPointer list);

  BOOL IsUpdated() {
    return updated_;
  }

  void ResetUpdated() {
    updated_ = FALSE;
  }

 protected:

  BOOL updated_;
  int last_index_;
  std::recursive_mutex mutex_;
};

using MessagesContainerPointer = MessagesContainer*;
