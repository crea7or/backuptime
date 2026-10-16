// Document modified at : Monday, May 03, 2010 11:01:00 PM , by user : Pavel Sokolov , from computer : CREA7OR
#include "engine/stdafx.h"

#include "item_folder.h"

#include "engine/native_helpers.h"
#include "file_operations.h"
#include "item_file.h"
#include "item_root.h"

ItemFolder::ItemFolder(ItemFolder* parent_item_folder) : Item(parent_item_folder) {
  type_ = TYPE_ITEM_FOLDER;
}

ItemFolder::~ItemFolder() {
}

BOOL ItemFolder::AddItem(const ItemPointer item) {
  BOOL result = FALSE;
  if (GetParentFolder() != NULL) {
    GetParentFolder()->AddItem(item);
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

BOOL ItemFolder::EnumLocalFolder(BOOL enumerate_sub_folders) {
  BOOL result = TRUE;
  HANDLE handle;
  std::wstring request;
  GetPath(&request);
  ItemRootPointer root = dynamic_cast<ItemRootPointer>(GetRoot());
  if (!root || !root->LockDirectory(request.c_str())) {
    return FALSE;
  }
  if (GetSnapshot()) {
    BY_HANDLE_FILE_INFORMATION actual = {};
    if (!file_ops::ReadIdentity(request.c_str(), &actual) || !file_ops::SameSnapshot(*GetSnapshot(), actual)) {
      return FALSE;
    }
  }
  backup::engine::CompleteSlash(&request);
  request += L"*.*";
  WIN32_FIND_DATA find_file_data;
  ItemFolderPointer item_ptr_folder;
  ItemFilePointer item_ptr_file;
  BOOL filter_pass;

  ItemRootPointer item_root = dynamic_cast<ItemRootPointer>(GetRoot());
  backup::engine::SelectionFilter* filters = item_root->GetFilters();

  handle = file_ops::FindFirst(request.c_str(), &find_file_data);
  if (handle == INVALID_HANDLE_VALUE) {
    return GetLastError() == ERROR_FILE_NOT_FOUND;
  }

  struct FindCloser {
    HANDLE handle;

    ~FindCloser() {
      FindClose(handle);
    }
  } close_find = {handle};

  while (handle != INVALID_HANDLE_VALUE)  // First file find for enumeration
  {
    if (file_ops::Cancelled())
      return FALSE;
    if (!backup::engine::IsDots(find_file_data.cFileName)) {
      if (find_file_data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
        if (enumerate_sub_folders && !(find_file_data.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT)) {
          filter_pass = TRUE;
          if (filters != NULL) {
            if (filters->FilterFolders()) {
              filter_pass = filters->Accept(&find_file_data);
            }
          }
          if (filter_pass) {
            item_ptr_folder = new ItemFolder(this);
            item_ptr_folder->SetFindData(&find_file_data);
            AddItem(item_ptr_folder);
            if (!item_ptr_folder->CaptureSnapshot(find_file_data) || !item_ptr_folder->EnumLocalFolder()) {
              result = FALSE;
            }
          }
        }
      } else {
        filter_pass = TRUE;
        if (filters != NULL) {
          filter_pass = filters->Accept(&find_file_data);
        }
        if (filter_pass) {
          item_ptr_file = new ItemFile(this);
          item_ptr_file->SetFindData(&find_file_data);
          AddItem(item_ptr_file);
          if (!item_ptr_file->CaptureSnapshot(find_file_data)) {
            result = FALSE;
          }
        }
      }
    }
    if (!FindNextFile(handle, &find_file_data)) {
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
    folder_name_ptr = name_.c_str();
  }
  ItemRoot guards;
  return file_ops::EnsureDirectory(folder_name_ptr, &guards) ? TRUE : FALSE;
}
