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

ItemRoot::ItemRoot(backup::engine::FolderSource* owner_folder) : ItemFolder(NULL) {
  owner_folder_ = owner_folder;
  type_ = TYPE_ITEM_ROOT;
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
  owner_folder_ = folder;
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
  DWORD64 size = 0;
  size_t count = items_.size();
  for (size_t cnt = 0; cnt < count; cnt++) {
    size += items_[cnt]->GetSize();
  }
  return size;
}

DWORD64 ItemRoot::GetTypesCount(const ItemType entry_type) {
  DWORD64 count_output = 0;
  size_t count = items_.size();
  for (size_t cnt = 0; cnt < count; cnt++) {
    if (items_[cnt]->GetType() == entry_type) {
      count_output++;
    }
  }
  return count_output;
}

BOOL ItemRoot::RemoveItemsLocaly(const ItemType entry_type, BOOL remove_read_only, backup::engine::Transfer* action_delete) {
  if (!ready_) {
    return FALSE;
  }
  BOOL result = TRUE;
  size_t count = items_.size();
  while (count > 0) {
    count--;
    if (items_[count]->GetType() == entry_type) {
      std::wstring path;
      items_[count]->GetPath(&path);
      action_delete->OnFileCheckpoint(file_ops::Checkpoint::before_delete, path.c_str());
      if (entry_type == TYPE_ITEM_FOLDER) {
        // Parent handles remain held. Removing a replaced final junction removes
        // the link itself; no further traversal occurs after releasing this leaf.
        UnlockDirectory(path.c_str());
        action_delete->OnFileCheckpoint(file_ops::Checkpoint::directory_unlocked, path.c_str());
      }
      if (!items_[count]->RemoveLocaly(remove_read_only, action_delete)) {
        return FALSE;
      }
    }
  };
  return result;
}

backup::engine::SelectionFilter* ItemRoot::GetFilters() {
  backup::engine::SelectionFilter* filters_container = NULL;
  if (GetOwner() != NULL) {
    filters_container = GetOwner()->Filter();
  }
  return filters_container;
}

void ItemRoot::GetMostHighSize(DWORD64* size_output) {
  size_t count = items_.size();
  for (size_t cnt = 0; cnt < count; cnt++) {
    if (items_[cnt]->GetSize() > *size_output) {
      *size_output = items_[cnt]->GetSize();
    }
  }
}

BOOL ItemRoot::CreateLocaly(LPCWSTR folder_name_ptr) {
  if (!ready_) {
    return FALSE;
  }
  BOOL result = TRUE;
  if (folder_name_ptr == NULL) {
    folder_name_ptr = name_.c_str();
  }
  if (!backup::engine::IsDrive(folder_name_ptr)) {
    result = file_ops::EnsureDirectory(folder_name_ptr, this) ? TRUE : FALSE;
  } else {
    const DWORD attributes = ::GetFileAttributes(folder_name_ptr);
    result = attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_DIRECTORY) && LockDirectory(folder_name_ptr);
  }
  return result;
}

BOOL ItemRoot::ActionCopy(ItemRoot* item_root, backup::engine::Transfer* action) {
  if (!ready_) {
    return FALSE;
  }
  BOOL result = TRUE;
  size_t count = items_.size();
  for (size_t cnt = 0; cnt < count; cnt++) {
    if (file_ops::Cancelled())
      return FALSE;
    if (!items_[cnt]->ActionCopy(item_root, action)) {
      result = FALSE;
    }
  }
  return result;
}

BOOL ItemRoot::ActionZip(const ArchivePointer archive, backup::engine::Transfer* action) {
  if (!ready_) {
    return FALSE;
  }
  BOOL result = TRUE;
  size_t count = items_.size();
  for (size_t cnt = 0; cnt < count; cnt++) {
    if (file_ops::Cancelled())
      return FALSE;
    if (!items_[cnt]->ActionZip(archive, action)) {
      result = FALSE;
    }
  }
  return result;
}
