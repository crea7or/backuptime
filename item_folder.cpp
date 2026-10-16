// Document modified at : Monday, May 03, 2010 11:01:00 PM , by user : Pavel Sokolov , from computer : CREA7OR
#include "engine/stdafx.h"

#include "item_folder.h"

#include "engine/native_helpers.h"
#include "file_operations.h"
#include "item_file.h"
#include "item_root.h"

ItemFolder::ItemFolder(ItemFolder* lp_ceParentItemFolder) : Item(lp_ceParentItemFolder) {
  m_enType = TYPE_ITEM_FOLDER;
}

ItemFolder::~ItemFolder() {
}

BOOL ItemFolder::AddItem(const LPITEM itemPtr) {
  BOOL result = FALSE;
  if (GetParentFolder() != NULL) {
    GetParentFolder()->AddItem(itemPtr);
    result = TRUE;
  }
  return result;
}

ItemFolder* ItemFolder::GetRoot() {
  if (GetParentFolder() == NULL) {
    return this;
  } else {
    return GetParentFolder()->GetRoot();
  }
}

BOOL ItemFolder::RemoveLocaly(BOOL read_only, backup::engine::Transfer* action) {
  std::wstring path;
  GetPath(&path);
  const BY_HANDLE_FILE_INFORMATION* snapshot = GetSnapshot();
  const BOOL result = snapshot && file_ops::DeleteSnapshot(
                                      path.c_str(), *snapshot, read_only, [action](file_ops::Checkpoint point, const std::wstring& name) {
                                        action->OnFileCheckpoint(point, name);
                                      });
  if (!result) {
    action->ReportFailure(path);
  }
  return result;
}

BOOL ItemFolder::EnumLocalFolder(BOOL l_boolEnumerateSubFolders) {
  BOOL result = TRUE;
  HANDLE l_hHandle;
  std::wstring l_csRequest;
  GetPath(&l_csRequest);
  LPITEMROOT root = dynamic_cast<LPITEMROOT>(GetRoot());
  if (!root || !root->LockDirectory(l_csRequest.c_str())) {
    return FALSE;
  }
  if (GetSnapshot()) {
    BY_HANDLE_FILE_INFORMATION actual = {};
    if (!file_ops::ReadIdentity(l_csRequest.c_str(), &actual) || !file_ops::SameSnapshot(*GetSnapshot(), actual)) {
      return FALSE;
    }
  }
  backup::engine::CompleteSlash(&l_csRequest);
  l_csRequest += L"*.*";
  WIN32_FIND_DATA l_stFindFileData;
  LPITEMFOLDER itemPtrFolder;
  LPITEMFILE itemPtrFile;
  BOOL l_boolFilterPass;

  LPITEMROOT itemRootPtr = dynamic_cast<LPITEMROOT>(GetRoot());
  backup::engine::SelectionFilter* lp_ceFilters = itemRootPtr->GetFilters();

  l_hHandle = file_ops::FindFirst(l_csRequest.c_str(), &l_stFindFileData);
  if (l_hHandle == INVALID_HANDLE_VALUE) {
    return GetLastError() == ERROR_FILE_NOT_FOUND;
  }

  struct FindCloser {
    HANDLE handle;

    ~FindCloser() {
      FindClose(handle);
    }
  } close_find = {l_hHandle};

  while (l_hHandle != INVALID_HANDLE_VALUE)  // First file find for enumeration
  {
    if (file_ops::Cancelled())
      return FALSE;
    if (!backup::engine::IsDots(l_stFindFileData.cFileName)) {
      if (l_stFindFileData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
        if (l_boolEnumerateSubFolders && !(l_stFindFileData.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT)) {
          l_boolFilterPass = TRUE;
          if (lp_ceFilters != NULL) {
            if (lp_ceFilters->FilterFolders()) {
              l_boolFilterPass = lp_ceFilters->Accept(&l_stFindFileData);
            }
          }
          if (l_boolFilterPass) {
            itemPtrFolder = new ItemFolder(this);
            itemPtrFolder->SetFindData(&l_stFindFileData);
            AddItem(itemPtrFolder);
            if (!itemPtrFolder->CaptureSnapshot(l_stFindFileData) || !itemPtrFolder->EnumLocalFolder()) {
              result = FALSE;
            }
          }
        }
      } else {
        l_boolFilterPass = TRUE;
        if (lp_ceFilters != NULL) {
          l_boolFilterPass = lp_ceFilters->Accept(&l_stFindFileData);
        }
        if (l_boolFilterPass) {
          itemPtrFile = new ItemFile(this);
          itemPtrFile->SetFindData(&l_stFindFileData);
          AddItem(itemPtrFile);
          if (!itemPtrFile->CaptureSnapshot(l_stFindFileData)) {
            result = FALSE;
          }
        }
      }
    }
    if (!FindNextFile(l_hHandle, &l_stFindFileData)) {
      if (GetLastError() != ERROR_NO_MORE_FILES) {
        result = FALSE;
      }
      break;
    }
  }
  return result;
}

BOOL ItemFolder::ActionCopy(ItemRoot* destination, backup::engine::Transfer* /*action*/) {
  std::wstring path;
  GetPathByRoot(&path, destination);
  return file_ops::EnsureDirectory(path.c_str(), destination) ? TRUE : FALSE;
}

BOOL ItemFolder::CreateLocaly(LPCWSTR folder_name_ptr) {
  if (folder_name_ptr == NULL) {
    folder_name_ptr = m_csName.c_str();
  }
  ItemRoot guards;
  return file_ops::EnsureDirectory(folder_name_ptr, &guards) ? TRUE : FALSE;
}
