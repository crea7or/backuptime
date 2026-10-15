// Document modified at : Monday, May 03, 2010 11:01:00 PM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"

#include "item_folder.h"

#include "file_operations.h"
#include "item_file.h"
#include "item_root.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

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

BOOL ItemFolder::RemoveLocaly(BOOL read_only, LPACTIONDELETE action) {
  CString path;
  GetPath(&path);
  const BY_HANDLE_FILE_INFORMATION* snapshot = GetSnapshot();
  const BOOL result =
      snapshot &&
      file_ops::DeleteSnapshot(path.GetString(), *snapshot, read_only, [action](file_ops::Checkpoint point, const std::wstring& name) {
        action->OnFileCheckpoint(point, name);
      });
  if (!result) {
    CEFileError error(path);
  }
  return result;
}

BOOL ItemFolder::EnumLocalFolder(BOOL l_boolEnumerateSubFolders) {
  BOOL result = TRUE;
  HANDLE l_hHandle;
  CString l_csRequest;
  GetPath(&l_csRequest);
  LPITEMROOT root = dynamic_cast<LPITEMROOT>(GetRoot());
  if (!root || !root->LockDirectory(l_csRequest)) {
    return FALSE;
  }
  if (GetSnapshot()) {
    BY_HANDLE_FILE_INFORMATION actual = {};
    if (!file_ops::ReadIdentity(l_csRequest.GetString(), &actual) || !file_ops::SameSnapshot(*GetSnapshot(), actual)) {
      return FALSE;
    }
  }
  CEHelper::CompleteSlash(&l_csRequest);
  l_csRequest += _T( "*.*" );
  WIN32_FIND_DATA l_stFindFileData;
  LPITEMFOLDER itemPtrFolder;
  LPITEMFILE itemPtrFile;
  BOOL l_boolFilterPass;

  LPITEMROOT itemRootPtr = dynamic_cast<LPITEMROOT>(GetRoot());
  LPFILTERSCONTAINER lp_ceFilters = itemRootPtr->GetFilters();

  l_hHandle = file_ops::FindFirst(l_csRequest, &l_stFindFileData);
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
    if (!CEFile::IsDots(l_stFindFileData.cFileName)) {
      if (l_stFindFileData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
        if (l_boolEnumerateSubFolders && !(l_stFindFileData.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT)) {
          l_boolFilterPass = TRUE;
          if (lp_ceFilters != NULL) {
            if (lp_ceFilters->GetFlags()->GetFlag(enFILTERS_FOLDERS)) {
              l_boolFilterPass = lp_ceFilters->CheckThePath(&l_stFindFileData);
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
          l_boolFilterPass = lp_ceFilters->CheckThePath(&l_stFindFileData);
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

BOOL ItemFolder::ActionCopy(ItemRoot* destination, LPACTIONCOPY /*action*/) {
  CString path;
  GetPathByRoot(&path, destination);
  return file_ops::EnsureDirectory(path.GetString(), destination) ? TRUE : FALSE;
}

BOOL ItemFolder::CreateLocaly(LPCWSTR folder_name_ptr) {
  if (folder_name_ptr == NULL) {
    folder_name_ptr = m_csName.GetString();
  }
  BOOL result = FALSE;
  CString l_csError, l_csTemp;
  if (CEFile::CreateFolder(folder_name_ptr)) {
    result = TRUE;
  } else {
    Core()->GetLanguage()->GetString(0x00, 0x19, &l_csTemp);
    l_csError.Format(l_csTemp.GetString(), folder_name_ptr);
    Core()->GetMessages()->AddMessage(l_csError, MICON_ERROR);
  }
  return result;
}
