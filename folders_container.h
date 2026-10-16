// Document modified at : Sunday, December 01, 2002 02:54:09 AM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "CEListCtrl.h"
#include "abstract_container.h"
#include "event.h"
#include "files_folder.h"

class FoldersContainer : public AbstractContainer {
 public:

  FoldersContainer();
  ~FoldersContainer() override;

  void AddListCtrlColumns(CEListCtrlPointer list_ctrl, const BOOL two_columns = TRUE) override;
  void SetColumnsWidth(CEListCtrlPointer list_ctrl, int = 0) override;

  void ContextMenu(const CEListCtrlPointer list_ctrl, CWnd* mfc_wnd);
  EntryPointer GetNew(const EntryType) override;

  void SetEventData(const EventResult& value);
};

using FoldersContainerPointer = FoldersContainer*;
