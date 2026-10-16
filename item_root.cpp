// Document modified at : Sunday, May 09, 2010 4:28:11 AM , by user : Pavel Sokolov , from computer : CREA7OR
#include "engine/stdafx.h"

#include "item_root.h"

#include "engine/native_helpers.h"
#include "file_operations.h"
#include "item_file.h"
#include "item_folder.h"

namespace {
bool AbsolutePath(LPCWSTR path, std::wstring* result) {
  if (!path || !*path) {
    return false;
  }
  const DWORD required = GetFullPathName(path, 0, nullptr, nullptr);
  if (!required || required > 32768) {
    return false;
  }
  std::vector<wchar_t> buffer(required, L'\0');
  const DWORD written = GetFullPathName(path, required, buffer.data(), nullptr);
  if (!written || written >= required) {
    return false;
  }
  result->assign(buffer.data(), written);
  if (result->size() > 3 && result->back() == L'\\') {
    result->pop_back();
  }
  // Device namespace paths are not ordinary backup folder names.
  return result->compare(0, 4, L"\\\\?\\") != 0 && result->compare(0, 4, L"\\\\.\\") != 0;
}

std::wstring DirectoryKey(const std::wstring& path) {
  std::wstring key(path);
  CharLowerBuff(&key[0], static_cast<DWORD>(key.size()));
  return key;
}
}  // namespace

ItemRoot::ItemRoot(backup::engine::FolderSource* lp_ceOwnerFolder) : ItemFolder(NULL) {
  mp_ceOwnerFolder = lp_ceOwnerFolder;
  m_enType = TYPE_ITEM_ROOT;
}

ItemRoot::~ItemRoot() {
  const DWORD error = GetLastError();
  for (const auto& directory : locked_directories_) {
    CloseHandle(directory.second);
    file_ops::ReleaseDirectory();
  }
  SetLastError(error);
}

BOOL ItemRoot::LockDirectory(LPCWSTR path) {
  std::wstring absolute;
  if (!AbsolutePath(path, &absolute)) {
    return FALSE;
  }
  size_t end = 0;
  if (absolute.size() >= 3 && absolute[1] == L':' && absolute[2] == L'\\') {
    end = 3;
  } else if (absolute.compare(0, 2, L"\\\\") == 0) {
    const size_t server = absolute.find(L'\\', 2);
    if (server == std::wstring::npos) {
      return FALSE;
    }
    end = absolute.find(L'\\', server + 1);
    if (end == std::wstring::npos) {
      end = absolute.size();
    }
  } else {
    return FALSE;
  }
  while (end <= absolute.size()) {
    if (file_ops::Cancelled())
      return FALSE;
    const std::wstring directory = absolute.substr(0, end);
    const std::wstring key = DirectoryKey(directory);
    if (locked_directories_.count(key) == 0) {
      // Retain no-follow handles until execution completes. Deny directory write,
      // rename and deletion so a validated ancestor cannot become a junction.
      if (!file_ops::ReserveDirectory())
        return FALSE;
      const HANDLE handle = CreateFile(directory.c_str(),
                                       FILE_LIST_DIRECTORY | FILE_READ_ATTRIBUTES,
                                       FILE_SHARE_READ,
                                       nullptr,
                                       OPEN_EXISTING,
                                       FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OPEN_REPARSE_POINT,
                                       nullptr);
      if (handle == INVALID_HANDLE_VALUE) {
        file_ops::ReleaseDirectory();
        return FALSE;
      }
      BY_HANDLE_FILE_INFORMATION info = {};
      if (!GetFileInformationByHandle(handle, &info) || !(info.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) ||
          (info.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT)) {
        CloseHandle(handle);
        file_ops::ReleaseDirectory();
        return FALSE;
      }
      try {
        locked_directories_.emplace(key, handle);
      } catch (...) {
        CloseHandle(handle);
        file_ops::ReleaseDirectory();
        throw;
      }
    }
    if (end == absolute.size()) {
      break;
    }
    size_t next = absolute.find(L'\\', end + (absolute[end] == L'\\' ? 1 : 0));
    end = next == std::wstring::npos ? absolute.size() : next;
  }
  return TRUE;
}

void ItemRoot::UnlockDirectory(LPCWSTR path) {
  std::wstring absolute;
  if (!AbsolutePath(path, &absolute)) {
    return;
  }
  const auto found = locked_directories_.find(DirectoryKey(absolute));
  if (found != locked_directories_.end()) {
    CloseHandle(found->second);
    file_ops::ReleaseDirectory();
    locked_directories_.erase(found);
  }
}

BOOL ItemRoot::SetUp(backup::engine::FolderSource* folder, BOOL enumerate) {
  RemoveAll();
  for (const auto& directory : locked_directories_) {
    CloseHandle(directory.second);
    file_ops::ReleaseDirectory();
  }
  locked_directories_.clear();
  ready_ = FALSE;
  selected_path_.clear();
  mp_ceOwnerFolder = folder;
  std::wstring path;
  if (!folder || !AbsolutePath(folder->Path(), &path)) {
    return FALSE;
  }
  selected_path_ = path;
  SetName(path.c_str());
  if (!enumerate) {
    ready_ = TRUE;
    return TRUE;
  }
  WIN32_FIND_DATA status = {};
  if (!backup::engine::Status(path.c_str(), &status)) {
    return FALSE;
  }
  if (status.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
    if (!LockDirectory(path.c_str())) {
      return FALSE;
    }
    if (!folder->ContentOnly() && !backup::engine::IsDrive(path.c_str())) {
      const size_t slash = path.rfind(L'\\');
      SetName(path.substr(0, slash + (slash == 2 ? 1 : 0)).c_str());
      ItemFolder* child = new ItemFolder(this);
      child->SetFindData(&status);
      child->SetName(path.substr(slash + 1).c_str());
      AddItem(child);
      ready_ = child->CaptureSnapshot(status) && child->EnumLocalFolder(folder->Recursive());
    } else {
      ready_ = EnumLocalFolder(folder->Recursive());
    }
  } else {
    const size_t slash = path.rfind(L'\\');
    const std::wstring parent = path.substr(0, slash + (slash == 2 ? 1 : 0));
    if (!LockDirectory(parent.c_str())) {
      return FALSE;
    }
    SetName(parent.c_str());
    ItemFile* file = new ItemFile(this);
    file->SetFindData(&status);
    file->SetName(path.substr(slash + 1).c_str());
    AddItem(file);
    ready_ = file->CaptureSnapshot(status);
  }
  return ready_;
}

DWORD64 ItemRoot::GetSize() {
  DWORD64 l_dword64Size = 0;
  size_t l_intCount = items_.size();
  for (size_t cnt = 0; cnt < l_intCount; cnt++) {
    l_dword64Size += items_[cnt]->GetSize();
  }
  return l_dword64Size;
}

DWORD64 ItemRoot::GetTypesCount(const TYPE_ITEM entryType) {
  DWORD64 l_dword64Count = 0;
  size_t l_intCount = items_.size();
  for (size_t cnt = 0; cnt < l_intCount; cnt++) {
    if (items_[cnt]->GetType() == entryType) {
      l_dword64Count++;
    }
  }
  return l_dword64Count;
}

BOOL ItemRoot::RemoveItemsLocaly(const TYPE_ITEM entryType, BOOL l_boolRemoveReadOnly, backup::engine::Transfer* lp_ceActionDelete) {
  if (!ready_) {
    return FALSE;
  }
  BOOL result = TRUE;
  size_t l_intCount = items_.size();
  while (l_intCount > 0) {
    l_intCount--;
    if (items_[l_intCount]->GetType() == entryType) {
      std::wstring path;
      items_[l_intCount]->GetPath(&path);
      lp_ceActionDelete->OnFileCheckpoint(file_ops::Checkpoint::before_delete, path.c_str());
      if (entryType == TYPE_ITEM_FOLDER) {
        // Parent handles remain held. Removing a replaced final junction removes
        // the link itself; no further traversal occurs after releasing this leaf.
        UnlockDirectory(path.c_str());
        lp_ceActionDelete->OnFileCheckpoint(file_ops::Checkpoint::directory_unlocked, path.c_str());
      }
      if (!items_[l_intCount]->RemoveLocaly(l_boolRemoveReadOnly, lp_ceActionDelete)) {
        return FALSE;
      }
    }
  };
  return result;
}

backup::engine::SelectionFilter* ItemRoot::GetFilters() {
  backup::engine::SelectionFilter* l_ceFiltersContainer = NULL;
  if (GetOwner() != NULL) {
    l_ceFiltersContainer = GetOwner()->Filter();
  }
  return l_ceFiltersContainer;
}

void ItemRoot::GetMostHighSize(DWORD64* lp_dword64size) {
  size_t l_intCount = items_.size();
  for (size_t cnt = 0; cnt < l_intCount; cnt++) {
    if (items_[cnt]->GetSize() > *lp_dword64size) {
      *lp_dword64size = items_[cnt]->GetSize();
    }
  }
}

BOOL ItemRoot::CreateLocaly(LPCWSTR folder_name_ptr) {
  if (!ready_) {
    return FALSE;
  }
  BOOL result = TRUE;
  if (folder_name_ptr == NULL) {
    folder_name_ptr = m_csName.c_str();
  }
  if (!backup::engine::IsDrive(folder_name_ptr)) {
    result = file_ops::EnsureDirectory(folder_name_ptr, this) ? TRUE : FALSE;
  } else {
    const DWORD attributes = ::GetFileAttributes(folder_name_ptr);
    result = attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_DIRECTORY) && LockDirectory(folder_name_ptr);
  }
  return result;
}

BOOL ItemRoot::ActionCopy(ItemRoot* itemRootPtr, backup::engine::Transfer* lp_ceAction) {
  if (!ready_) {
    return FALSE;
  }
  BOOL result = TRUE;
  size_t l_intCount = items_.size();
  for (size_t cnt = 0; cnt < l_intCount; cnt++) {
    if (file_ops::Cancelled())
      return FALSE;
    if (!items_[cnt]->ActionCopy(itemRootPtr, lp_ceAction)) {
      result = FALSE;
    }
  }
  return result;
}

BOOL ItemRoot::ActionZip(const LP7ZIP lp_ce7ZipFile, backup::engine::Transfer* lp_ceAction) {
  if (!ready_) {
    return FALSE;
  }
  BOOL result = TRUE;
  size_t l_intCount = items_.size();
  for (size_t cnt = 0; cnt < l_intCount; cnt++) {
    if (file_ops::Cancelled())
      return FALSE;
    if (!items_[cnt]->ActionZip(lp_ce7ZipFile, lp_ceAction)) {
      result = FALSE;
    }
  }
  return result;
}
