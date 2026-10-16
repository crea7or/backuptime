// Document modified at : Sunday, December 01, 2002 03:28:02 AM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"

#include "folders_container.h"

#include "folder_custom.h"
#include "folder_dynamic.h"

FoldersContainer::FoldersContainer() {
}

FoldersContainer::~FoldersContainer() {
}

EntryPointer FoldersContainer::GetNew(const EntryType entry_type) {
  EntryPointer entry = NULL;
  switch (entry_type) {
    case TYPE_FOLDER:
      entry = new FilesFolder;
      break;
    case TYPE_FOLDER_DYNAMIC:
      entry = new FolderDynamic;
      break;
    case TYPE_FOLDER_CUSTOM:
      entry = new FolderCustom;
      break;
  }
  return entry;
}

void FoldersContainer::SetEventData(const EventResult& value) {
  EntryPointer entry;
  FolderCustomPointer folder;
  entry = GetFirstEntry();
  while (entry != NULL) {
    folder = dynamic_cast<FolderCustomPointer>(entry);
    if (folder != NULL) {
      folder->SetEventData(value);
    }
    entry = GetNextEntry();
  }
}

void FoldersContainer::ContextMenu(const CEListCtrlPointer list_ctrl, CWnd* mfc_wnd) {
  FilesFolderPointer folder = dynamic_cast<FilesFolderPointer>(GetEntryFromList(list_ctrl));
  CMenu mfc_menu;
  mfc_menu.CreatePopupMenu();
  POINT point;
  RECT rect;
  GetCursorPos(&point);
  if (folder != NULL) {
    point.y = 0;
    list_ctrl->GetWindowRect(&rect);
    point.y = rect.top;
    list_ctrl->GetItemRect(folder->GetListItem(), &rect, LVIR_LABEL);
    point.y += rect.bottom + 1;
  }

  if (Core()->GetLanguage()->GetMenu(LNG_GROUP_FOLDER_MENU, &mfc_menu)) {
    CString text;
    if (folder == NULL) {
      mfc_menu.EnableMenuItem(ID_FOLDER_COPY, MF_GRAYED);
      mfc_menu.EnableMenuItem(ID_FOLDER_EDIT, MF_GRAYED);
      mfc_menu.EnableMenuItem(ID_FOLDER_EDIT_SPECIFIC, MF_GRAYED);
      mfc_menu.EnableMenuItem(ID_FOLDER_DELETE, MF_GRAYED);
    } else {
      if (folder->GetType() == TYPE_FOLDER) {
        mfc_menu.EnableMenuItem(ID_FOLDER_EDIT_SPECIFIC, MF_GRAYED);
      }
    }
    mfc_wnd->SetForegroundWindow();
    int selected = TrackPopupMenuEx(
        mfc_menu.GetSafeHmenu(), TPM_LEFTALIGN | TPM_TOPALIGN | TPM_RETURNCMD, point.x, point.y, mfc_wnd->GetSafeHwnd(), NULL);
    if (selected) {
      switch (selected) {
        case ID_FOLDER_ADD:
          AddNew(TYPE_FOLDER, 0, list_ctrl);
          break;
        case ID_FOLDER_ADD_CUSTOM:
          AddNew(TYPE_FOLDER_CUSTOM, 1, list_ctrl);
          break;
        case ID_FOLDER_ADD_DYNAMIC:
          AddNew(TYPE_FOLDER_DYNAMIC, 1, list_ctrl);
          break;
        case ID_FOLDER_COPY:
          AddNewCopy(folder, list_ctrl);
          break;
        case ID_FOLDER_EDIT:
          EditEntry(list_ctrl, 0);
          break;
        case ID_FOLDER_EDIT_SPECIFIC:
          EditEntry(list_ctrl, 1);
          break;
        case ID_FOLDER_DELETE:
          DeleteEntryPlus(list_ctrl);
          break;
      }
    }
  }
}
