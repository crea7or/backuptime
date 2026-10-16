// Document modified at : Sunday, December 01, 2002 03:28:02 AM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"

#include "folders_container.h"

#include "folder_custom.h"
#include "folder_dynamic.h"

FoldersContainer::FoldersContainer() {
}

FoldersContainer::~FoldersContainer() {
}

LPENTRY FoldersContainer::GetNew(const TYPE_ENTRY entryType) {
  LPENTRY entryPtr = NULL;
  switch (entryType) {
    case TYPE_FOLDER:
      entryPtr = new FilesFolder;
      break;
    case TYPE_FOLDER_DYNAMIC:
      entryPtr = new FolderDynamic;
      break;
    case TYPE_FOLDER_CUSTOM:
      entryPtr = new FolderCustom;
      break;
  }
  return entryPtr;
}

void FoldersContainer::SetEventData(const EVENT_RESULT& value) {
  LPENTRY entryPtr;
  LPFOLDERCUSTOM folderPtr;
  entryPtr = GetFirstEntry();
  while (entryPtr != NULL) {
    folderPtr = dynamic_cast<LPFOLDERCUSTOM>(entryPtr);
    if (folderPtr != NULL) {
      folderPtr->SetEventData(value);
    }
    entryPtr = GetNextEntry();
  }
}

void FoldersContainer::ContextMenu(const LPELISTCTRL listCtrlPtr, CWnd* mfcWndPtr) {
  LPFOLDER lp_ceFolder = dynamic_cast<LPFOLDER>(GetEntryFromList(listCtrlPtr));
  CMenu mfcMenu;
  mfcMenu.CreatePopupMenu();
  POINT l_stPoint;
  RECT l_stRect;
  GetCursorPos(&l_stPoint);
  if (lp_ceFolder != NULL) {
    l_stPoint.y = 0;
    listCtrlPtr->GetWindowRect(&l_stRect);
    l_stPoint.y = l_stRect.top;
    listCtrlPtr->GetItemRect(lp_ceFolder->GetListItem(), &l_stRect, LVIR_LABEL);
    l_stPoint.y += l_stRect.bottom + 1;
  }

  if (Core()->GetLanguage()->GetMenu(0xF3, &mfcMenu)) {
    CString l_csText;
    if (lp_ceFolder == NULL) {
      mfcMenu.EnableMenuItem(ID_FOLDER_COPY, MF_GRAYED);
      mfcMenu.EnableMenuItem(ID_FOLDER_EDIT, MF_GRAYED);
      mfcMenu.EnableMenuItem(ID_FOLDER_EDIT_SPECIFIC, MF_GRAYED);
      mfcMenu.EnableMenuItem(ID_FOLDER_DELETE, MF_GRAYED);
    } else {
      if (lp_ceFolder->GetType() == TYPE_FOLDER) {
        mfcMenu.EnableMenuItem(ID_FOLDER_EDIT_SPECIFIC, MF_GRAYED);
      }
    }
    mfcWndPtr->SetForegroundWindow();
    int l_intSelected = TrackPopupMenuEx(
        mfcMenu.GetSafeHmenu(), TPM_LEFTALIGN | TPM_TOPALIGN | TPM_RETURNCMD, l_stPoint.x, l_stPoint.y, mfcWndPtr->GetSafeHwnd(), NULL);
    if (l_intSelected) {
      switch (l_intSelected) {
        case ID_FOLDER_ADD:
          AddNew(TYPE_FOLDER, 0, listCtrlPtr);
          break;
        case ID_FOLDER_ADD_CUSTOM:
          AddNew(TYPE_FOLDER_CUSTOM, 1, listCtrlPtr);
          break;
        case ID_FOLDER_ADD_DYNAMIC:
          AddNew(TYPE_FOLDER_DYNAMIC, 1, listCtrlPtr);
          break;
        case ID_FOLDER_COPY:
          AddNewCopy(lp_ceFolder, listCtrlPtr);
          break;
        case ID_FOLDER_EDIT:
          EditEntry(listCtrlPtr, 0);
          break;
        case ID_FOLDER_EDIT_SPECIFIC:
          EditEntry(listCtrlPtr, 1);
          break;
        case ID_FOLDER_DELETE:
          DeleteEntryPlus(listCtrlPtr);
          break;
      }
    }
  }
}
