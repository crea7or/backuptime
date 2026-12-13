#include "stdafx.h"

#include "action_sync.h"

#include <algorithm>
#include <cstddef>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>

#include "action_sync_dialog.h"
#include "gitignore.h"
#include "job.h"
#include "logging.h"

namespace {
class FileHandle {
 public:

  explicit FileHandle(HANDLE handle) : handle_(handle) {
  }

  ~FileHandle() {
    if (handle_ != INVALID_HANDLE_VALUE) {
      CloseHandle(handle_);
    }
  }

  HANDLE get() const {
    return handle_;
  }

 private:

  HANDLE handle_;
  FileHandle(const FileHandle&) = delete;
  FileHandle& operator=(const FileHandle&) = delete;
};

// Holds no-follow handles on validated directories until the run completes. Directory
// write, rename and deletion are denied so a checked ancestor cannot become a junction.
class DirectoryGuards {
 public:

  DirectoryGuards() {
  }

  ~DirectoryGuards() {
    for (const auto& directory : locked_) {
      CloseHandle(directory.second);
    }
  }

  BOOL LockDirectory(LPCWSTR path);
  void UnlockDirectory(LPCWSTR path);

 private:

  std::map<std::wstring, HANDLE> locked_;
  DirectoryGuards(const DirectoryGuards&) = delete;
  DirectoryGuards& operator=(const DirectoryGuards&) = delete;
};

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

BOOL DirectoryGuards::LockDirectory(LPCWSTR path) {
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
    const std::wstring directory = absolute.substr(0, end);
    const std::wstring key = DirectoryKey(directory);
    if (locked_.count(key) == 0) {
      const HANDLE handle = CreateFile(directory.c_str(),
                                       FILE_LIST_DIRECTORY | FILE_READ_ATTRIBUTES,
                                       FILE_SHARE_READ,
                                       nullptr,
                                       OPEN_EXISTING,
                                       FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OPEN_REPARSE_POINT,
                                       nullptr);
      if (handle == INVALID_HANDLE_VALUE) {
        return FALSE;
      }
      BY_HANDLE_FILE_INFORMATION info = {};
      if (!GetFileInformationByHandle(handle, &info) || !(info.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) ||
          (info.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT)) {
        CloseHandle(handle);
        return FALSE;
      }
      try {
        locked_.emplace(key, handle);
      } catch (...) {
        CloseHandle(handle);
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

void DirectoryGuards::UnlockDirectory(LPCWSTR path) {
  std::wstring absolute;
  if (!AbsolutePath(path, &absolute)) {
    return;
  }
  const auto found = locked_.find(DirectoryKey(absolute));
  if (found != locked_.end()) {
    CloseHandle(found->second);
    locked_.erase(found);
  }
}

struct PathLess {
  bool operator()(const std::wstring& left, const std::wstring& right) const {
    return CompareStringOrdinal(left.c_str(), static_cast<int>(left.size()), right.c_str(), static_cast<int>(right.size()), TRUE) ==
           CSTR_LESS_THAN;
  }
};

bool Within(const std::wstring& path, const std::wstring& parent) {
  return path.size() >= parent.size() &&
         CompareStringOrdinal(path.c_str(), static_cast<int>(parent.size()), parent.c_str(), static_cast<int>(parent.size()), TRUE) ==
             CSTR_EQUAL &&
         (path.size() == parent.size() || parent.back() == L'\\' || path[parent.size()] == L'\\');
}

std::wstring Join(const std::wstring& directory, const std::wstring& relative) {
  return directory + (directory.back() == L'\\' ? L"" : L"\\") + relative;
}

bool OrdinaryPath(LPCWSTR value, std::wstring* path) {
  if (!value || !*value || PathIsRelative(value)) {
    return false;
  }
  std::wstring input(value);
  std::replace(input.begin(), input.end(), L'/', L'\\');
  if (!(input.size() >= 3 && input[1] == L':' && input[2] == L'\\') && input.compare(0, 2, L"\\\\") != 0) {
    return false;
  }
  if (input.compare(0, 4, L"\\\\?\\") == 0 || input.compare(0, 4, L"\\\\.\\") == 0 || input.find_first_of(L"*?", 0) != std::wstring::npos ||
      input.find(L':', 2) != std::wstring::npos) {
    return false;
  }
  wchar_t buffer[MAX_PATH] = {};
  const DWORD size = GetFullPathName(input.c_str(), MAX_PATH, buffer, nullptr);
  if (!size || size >= MAX_PATH) {
    return false;
  }
  path->assign(buffer, size);
  while (path->size() > 3 && path->back() == L'\\') {
    path->pop_back();
  }
  for (size_t i = 0; i < path->size(); ++i) {
    if (((*path)[i] == L'.' || (*path)[i] == L' ') && (i + 1 == path->size() || (*path)[i + 1] == L'\\')) {
      return false;
    }
  }
  return true;
}

// Resolve the nearest existing ancestor through a handle, including SUBST and
// short-name aliases, before creating a missing destination. Lock every ancestor.
bool ResolveGuarded(const std::wstring& path, DirectoryGuards* guards, std::wstring* canonical) {
  std::wstring ancestor(path);
  for (;;) {
    const DWORD attributes = GetFileAttributes(ancestor.c_str());
    if (attributes != INVALID_FILE_ATTRIBUTES) {
      if (!(attributes & FILE_ATTRIBUTE_DIRECTORY) || !guards->LockDirectory(ancestor.c_str())) {
        return false;
      }
      FileHandle handle(CreateFile(ancestor.c_str(),
                                   FILE_READ_ATTRIBUTES,
                                   FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                                   nullptr,
                                   OPEN_EXISTING,
                                   FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OPEN_REPARSE_POINT,
                                   nullptr));
      wchar_t final_path[32768] = {};
      const DWORD size = GetFinalPathNameByHandle(handle.get(), final_path, 32768, VOLUME_NAME_NT);
      if (!size || size >= 32768) {
        return false;
      }
      canonical->assign(final_path, size);
      *canonical += path.substr(ancestor.size());
      while (canonical->size() > 1 && canonical->back() == L'\\') {
        canonical->pop_back();
      }
      return true;
    }
    if (GetLastError() != ERROR_FILE_NOT_FOUND && GetLastError() != ERROR_PATH_NOT_FOUND) {
      return false;
    }
    const size_t slash = ancestor.rfind(L'\\');
    if (slash == std::wstring::npos || slash < 2 || ancestor.size() <= 3) {
      return false;
    }
    ancestor.resize(slash == 2 ? 3 : slash);
  }
}

bool EnsureDirectory(const std::wstring& path, DirectoryGuards* guards) {
  std::vector<std::wstring> missing;
  std::wstring ancestor(path);
  while (GetFileAttributes(ancestor.c_str()) == INVALID_FILE_ATTRIBUTES) {
    if (GetLastError() != ERROR_FILE_NOT_FOUND && GetLastError() != ERROR_PATH_NOT_FOUND) {
      return false;
    }
    missing.push_back(ancestor);
    const size_t slash = ancestor.rfind(L'\\');
    if (slash == std::wstring::npos || ancestor.size() <= 3) {
      return false;
    }
    ancestor.resize(slash == 2 ? 3 : slash);
  }
  if (!guards->LockDirectory(ancestor.c_str())) {
    return false;
  }
  for (auto i = missing.rbegin(); i != missing.rend(); ++i) {
    if ((!CreateDirectory(i->c_str(), nullptr) && GetLastError() != ERROR_ALREADY_EXISTS) || !guards->LockDirectory(i->c_str())) {
      return false;
    }
  }
  return guards->LockDirectory(path.c_str()) != FALSE;
}

struct Node {
  WIN32_FIND_DATA data;

  bool directory() const {
    return (data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
  }
};

using Tree = std::map<std::wstring, Node, PathLess>;
using Paths = std::set<std::wstring, PathLess>;

bool Protected(const std::wstring& relative, const Paths& exclusions) {
  std::wstring ancestor(relative);
  for (;;) {
    if (exclusions.count(ancestor)) {
      return true;
    }
    const size_t slash = ancestor.rfind(L'\\');
    if (slash == std::wstring::npos) {
      break;
    }
    ancestor.resize(slash);
  }
  return false;
}

bool ContainsExcluded(const std::wstring& directory, const Paths& exclusions) {
  const auto found = exclusions.lower_bound(Join(directory, L""));
  return found != exclusions.end() && Within(*found, directory);
}

// Logs why sync stops and returns false. The Windows error is taken at the call, before
// anything else can change it; pass 0 when the reason is not a Windows error.
bool Fail(LPCWSTR what, const std::wstring& path, DWORD code = GetLastError()) {
  if (code != 0) {
    Logging::Error(L"Sync stopped: %s: %s. %s", what, path.c_str(), Logging::WindowsError(code).GetString());
  } else {
    Logging::Error(L"Sync stopped: %s: %s", what, path.c_str());
  }
  return false;
}

struct SyncCounts {
  DWORD64 copied = 0;
  DWORD64 unchanged = 0;
  DWORD64 deleted = 0;
  DWORD64 failed = 0;
};

// ignores: .gitignore rules of the source tree, or null. load_rules reads the rules of
// each folder while scanning (the source); the target is checked with the same rules,
// so ignored target items are neither replaced nor deleted.
bool Scan(const std::wstring& root,
          FilesFolder* settings,
          DirectoryGuards* guards,
          Tree* tree,
          Paths* exclusions,
          const Job* job,
          GitIgnore* ignores,
          bool load_rules) {
  std::vector<std::wstring> pending(1, L"");
  while (!pending.empty()) {
    const std::wstring relative = pending.back();
    pending.pop_back();
    const std::wstring path = relative.empty() ? root : Join(root, relative);
    if (!guards->LockDirectory(path.c_str())) {
      return Fail(L"the folder cannot be locked against changes (in use, or a link)", path);
    }
    std::wstring error;
    if (ignores && load_rules) {
      const size_t before = ignores->GetRuleCount();
      if (!ignores->LoadDirectory(root, relative, &error)) {
        return Fail(L"the .gitignore rules cannot be read", error, 0);
      }
      if (ignores->GetRuleCount() != before) {
        Logging::Detail(L"Using %Iu .gitignore rules from %s", ignores->GetRuleCount() - before, path.c_str());
      }
    }
    WIN32_FIND_DATA data = {};
    const HANDLE find = FindFirstFile(Join(path, L"*").c_str(), &data);
    if (find == INVALID_HANDLE_VALUE) {
      if (GetLastError() == ERROR_FILE_NOT_FOUND) {
        continue;
      }
      return Fail(L"the folder cannot be listed; exclude it with a filter if it is not needed", path);
    }

    struct FindCloser {
      HANDLE handle;

      ~FindCloser() {
        FindClose(handle);
      }
    } closer = {find};

    do {
      if (job && job->IsStopRequested()) {
        return false;
      }
      if (CEFile::IsDots(data.cFileName)) {
        continue;
      }
      const std::wstring name(data.cFileName);
      const std::wstring key = relative.empty() ? name : Join(relative, name);
      if (name.back() == L'.' || name.back() == L' ') {
        return Fail(L"names ending with a dot or a space are not supported", Join(root, key), 0);
      }
      if (Join(root, key).size() >= MAX_PATH) {
        return Fail(L"the path is longer than 259 characters", Join(root, key), 0);
      }
      const bool directory = (data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
      const bool match = (directory ? settings->GetFilters()->CheckTheFolder(&data) : settings->GetFilters()->CheckThePath(&data)) != FALSE;
      // folders are not entered when ignored, so only the entry itself needs checking
      const bool ignored = ignores && ignores->IsIgnoredEntry(key, directory);
      if (ignored || !match || (directory && !settings->GetSubFolders())) {
        Logging::Detail(ignored ? L"Left out by .gitignore: %s" : L"Left out by filters: %s", Join(root, key).c_str());
        exclusions->insert(key);
        continue;
      }
      // Never follow a managed link, including file links and mount points. An
      // excluded link stays outside the mirror scope with its target untouched.
      if (data.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) {
        return Fail(L"links, junctions and mount points are not synchronized; exclude them with a filter", Join(root, key), 0);
      }
      if (!tree->emplace(key, Node{data}).second) {
        return Fail(L"two entries have the same name", Join(root, key), 0);
      }
      if (directory) {
        pending.push_back(key);
      }
    } while (FindNextFile(find, &data));
    if (GetLastError() != ERROR_NO_MORE_FILES) {
      return Fail(L"the folder cannot be listed completely", path);
    }
  }
  return true;
}

bool AllowReadOnly(const std::wstring& path, BOOL allow, DWORD* original) {
  *original = GetFileAttributes(path.c_str());
  if (*original == INVALID_FILE_ATTRIBUTES) {
    return GetLastError() == ERROR_FILE_NOT_FOUND || GetLastError() == ERROR_PATH_NOT_FOUND;
  }
  if (*original & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)) {
    return false;
  }
  if (!(*original & FILE_ATTRIBUTE_READONLY)) {
    return true;
  }
  if (!allow) {
    return false;
  }
  FileHandle file(CreateFile(path.c_str(),
                             FILE_READ_ATTRIBUTES,
                             FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                             nullptr,
                             OPEN_EXISTING,
                             FILE_FLAG_OPEN_REPARSE_POINT,
                             nullptr));
  BY_HANDLE_FILE_INFORMATION info = {};
  // Clearing attributes on a hard link would change its other names, possibly
  // in the source. Such read-only links require manual resolution.
  return GetFileInformationByHandle(file.get(), &info) && info.nNumberOfLinks == 1 &&
         SetFileAttributes(path.c_str(), *original & ~FILE_ATTRIBUTE_READONLY);
}

bool RenameGuarded(LPCWSTR temporary, const std::wstring& target, DirectoryGuards* guards) {
  const std::wstring parent = target.substr(0, target.rfind(L'\\'));
  // Renaming a child requires opening its parent for write on Windows. Retain a
  // no-delete directory handle and a no-delete data handle to the temporary file
  // while relaxing only this parent's write sharing. The directory cannot move,
  // and the pinned child keeps it nonempty so it cannot become a reparse point.
  FileHandle directory(CreateFile(parent.c_str(),
                                  FILE_LIST_DIRECTORY | FILE_READ_ATTRIBUTES,
                                  FILE_SHARE_READ | FILE_SHARE_WRITE,
                                  nullptr,
                                  OPEN_EXISTING,
                                  FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OPEN_REPARSE_POINT,
                                  nullptr));
  FileHandle file(CreateFile(temporary,
                             DELETE | FILE_READ_DATA,
                             FILE_SHARE_READ | FILE_SHARE_WRITE,
                             nullptr,
                             OPEN_EXISTING,
                             FILE_FLAG_OPEN_REPARSE_POINT,
                             nullptr));
  if (directory.get() == INVALID_HANDLE_VALUE || file.get() == INVALID_HANDLE_VALUE) {
    return false;
  }
  const size_t bytes = target.size() * sizeof(wchar_t);
  std::vector<BYTE> storage(sizeof(FILE_RENAME_INFO) + bytes, BYTE(0));
  FILE_RENAME_INFO* rename = reinterpret_cast<FILE_RENAME_INFO*>(storage.data());
  rename->ReplaceIfExists = TRUE;
  rename->FileNameLength = static_cast<DWORD>(bytes);
  memcpy(rename->FileName, target.c_str(), bytes);
  guards->UnlockDirectory(parent.c_str());
  const BOOL renamed = SetFileInformationByHandle(file.get(), FileRenameInfo, rename, static_cast<DWORD>(storage.size()));
  const BOOL relocked = guards->LockDirectory(parent.c_str());
  return renamed && relocked;
}

DWORD CALLBACK CopyProgress(LARGE_INTEGER, LARGE_INTEGER, LARGE_INTEGER, LARGE_INTEGER,
                            DWORD, DWORD, HANDLE, HANDLE, LPVOID context) {
  const auto* job = static_cast<const Job*>(context);
  return job->IsStopRequested() ? PROGRESS_CANCEL : PROGRESS_CONTINUE;
}

// Leaves the reason of a failure in GetLastError; *copied tells a copy from an unchanged file.
bool CopyRegular(const std::wstring& source,
                 const std::wstring& target,
                 BOOL only_changed,
                 BOOL read_only,
                 DirectoryGuards* guards,
                 bool* copied,
                 const Job* job) {
  *copied = false;
  FileHandle input(
      CreateFile(source.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT, nullptr));
  BY_HANDLE_FILE_INFORMATION info = {};
  if (!GetFileInformationByHandle(input.get(), &info)) {
    return false;
  }
  if (info.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)) {
    SetLastError(ERROR_CANT_ACCESS_FILE);
    return false;
  }
  WIN32_FILE_ATTRIBUTE_DATA existing = {};
  if (only_changed && GetFileAttributesEx(target.c_str(), GetFileExInfoStandard, &existing) &&
      !(existing.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)) &&
      existing.nFileSizeHigh == info.nFileSizeHigh && existing.nFileSizeLow == info.nFileSizeLow &&
      CompareFileTime(&existing.ftLastWriteTime, &info.ftLastWriteTime) == 0) {
    return true;
  }
  const size_t slash = target.rfind(L'\\');
  wchar_t temporary[MAX_PATH] = {};
  if (!GetTempFileName(target.substr(0, slash + 1).c_str(), L"bts", 0, temporary)) {
    return false;
  }
  bool success = CopyFileEx(source.c_str(), temporary, job ? CopyProgress : nullptr, const_cast<Job*>(job),
                            nullptr, COPY_FILE_ALLOW_DECRYPTED_DESTINATION) != FALSE;
  DWORD failure = success ? ERROR_SUCCESS : GetLastError();
  if (success) {
    const DWORD attributes = GetFileAttributes(temporary);
    success = attributes != INVALID_FILE_ATTRIBUTES && SetFileAttributes(temporary, attributes & ~FILE_ATTRIBUTE_READONLY);
    if (success) {
      FileHandle output(CreateFile(temporary, GENERIC_WRITE, 0, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr));
      success = output.get() != INVALID_HANDLE_VALUE && FlushFileBuffers(output.get());
    }
    success = success && SetFileAttributes(temporary, attributes);
  }
  if (success && job && job->IsStopRequested()) {
    success = false;
    failure = ERROR_REQUEST_ABORTED;
  }
  if (!success && failure == 0) {
    failure = GetLastError();
  }
  DWORD original = INVALID_FILE_ATTRIBUTES;
  if (success) {
    success = AllowReadOnly(target, read_only, &original);
    if (!success) {
      // a read-only target needs "Replace/delete read-only target files"
      failure = GetLastError() ? GetLastError() : ERROR_ACCESS_DENIED;
    } else {
      success = RenameGuarded(temporary, target, guards);
      if (!success) {
        failure = GetLastError();
      }
    }
    if (!success && original != INVALID_FILE_ATTRIBUTES) {
      SetFileAttributes(target.c_str(), original);
    }
  }
  if (!success) {
    SetFileAttributes(temporary, FILE_ATTRIBUTE_NORMAL);
    DeleteFile(temporary);
    SetLastError(failure);
  }
  *copied = success;
  return success;
}

bool Synchronize(ActionSync* action, FilesFolder* settings, const std::wstring& source, const std::wstring& target,
                 SyncCounts* counts, const Job* job) {
  DirectoryGuards source_guards, target_guards;
  const DWORD attributes = GetFileAttributes(source.c_str());
  std::wstring source_name, target_name;
  if (attributes == INVALID_FILE_ATTRIBUTES) {
    return Fail(L"the source folder cannot be found", source);
  }
  if (!(attributes & FILE_ATTRIBUTE_DIRECTORY)) {
    return Fail(L"the source is not a folder", source, 0);
  }
  if (!ResolveGuarded(source, &source_guards, &source_name)) {
    return Fail(L"the source folder cannot be resolved or locked", source);
  }
  if (!ResolveGuarded(target, &target_guards, &target_name)) {
    return Fail(L"the target folder or its nearest existing parent cannot be resolved or locked", target);
  }
  if (Within(source_name, target_name) || Within(target_name, source_name)) {
    return Fail(L"source and target overlap (one is inside the other)", source + L" / " + target, 0);
  }
  Tree sources, targets;
  Paths excluded_sources, excluded_targets;
  GitIgnore rules;
  GitIgnore* ignores = settings->GetFilters()->GetRespectGitIgnore() ? &rules : nullptr;
  if (!Scan(source, settings, &source_guards, &sources, &excluded_sources, job, ignores, true)) {
    return false;
  }
  const DWORD target_attributes = GetFileAttributes(target.c_str());
  if (target_attributes != INVALID_FILE_ATTRIBUTES) {
    if (!Scan(target, settings, &target_guards, &targets, &excluded_targets, job, ignores, false)) {
      return false;
    }
  } else if (GetLastError() != ERROR_FILE_NOT_FOUND && GetLastError() != ERROR_PATH_NOT_FOUND) {
    return Fail(L"the target folder cannot be read", target);
  }
  for (const auto& node : sources) {
    if (job && job->IsStopRequested()) {
      return false;
    }
    const auto existing = targets.find(node.first);
    if (Protected(node.first, excluded_targets)) {
      return Fail(L"a source entry is excluded in the target by filters or .gitignore", Join(target, node.first), 0);
    }
    if (existing != targets.end() && existing->second.directory() != node.second.directory()) {
      return Fail(L"a file in one folder is a folder in the other", Join(target, node.first), 0);
    }
  }
  if (!EnsureDirectory(target, &target_guards)) {
    return Fail(L"the target folder cannot be created", target);
  }
  bool success = true;
  for (const auto& node : sources) {
    if (job && job->IsStopRequested()) {
      return false;
    }
    const std::wstring destination = Join(target, node.first);
    if (node.second.directory()) {
      if (!EnsureDirectory(destination, &target_guards)) {
        return Fail(L"a target folder cannot be created", destination);
      }
      continue;
    }
    bool copied = false;
    if (!CopyRegular(Join(source, node.first),
                     destination,
                     action->GetOptionOnlyNewAndModified(),
                     action->GetReplaceReadOnly(),
                     &target_guards,
                     &copied,
                     job)) {
      const DWORD code = GetLastError();
      if (job && job->IsStopRequested()) {
        return false;
      }
      Logging::Error(L"Sync: cannot copy %s to %s. %s", Join(source, node.first).c_str(), destination.c_str(), Logging::WindowsError(code).GetString());
      ++counts->failed;
      success = false;
    } else if (copied) {
      Logging::Detail(L"Copied: %s", destination.c_str());
      ++counts->copied;
    } else {
      Logging::Detail(L"Unchanged: %s", destination.c_str());
      ++counts->unchanged;
    }
  }
  // Incomplete copies must not cause destructive pruning of the old target.
  if (!success) {
    Logging::Warning(L"Sync: items only in the target were not deleted because some files could not be copied.");
    return false;
  }
  if (!action->GetDeleteExtra()) {
    return true;
  }
  for (auto node = targets.rbegin(); node != targets.rend(); ++node) {
    if (job && job->IsStopRequested()) {
      return false;
    }
    if (sources.count(node->first) || Protected(node->first, excluded_sources)) {
      continue;
    }
    if (ContainsExcluded(node->first, excluded_sources) || ContainsExcluded(node->first, excluded_targets)) {
      continue;
    }
    const std::wstring path = Join(target, node->first);
    if (node->second.directory()) {
      target_guards.UnlockDirectory(path.c_str());
      if (!RemoveDirectory(path.c_str())) {
        Logging::Error(L"Sync: cannot delete folder %s. %s", path.c_str(), Logging::LastWindowsError().GetString());
        ++counts->failed;
        success = false;
      } else {
        Logging::Detail(L"Deleted: %s", path.c_str());
        ++counts->deleted;
      }
    } else {
      DWORD original = INVALID_FILE_ATTRIBUTES;
      if (!AllowReadOnly(path, action->GetReplaceReadOnly(), &original) || !DeleteFile(path.c_str())) {
        const DWORD code = GetLastError() ? GetLastError() : ERROR_ACCESS_DENIED;
        if (original != INVALID_FILE_ATTRIBUTES) {
          SetFileAttributes(path.c_str(), original);
        }
        Logging::Error(L"Sync: cannot delete %s. %s", path.c_str(), Logging::WindowsError(code).GetString());
        ++counts->failed;
        success = false;
      } else {
        Logging::Detail(L"Deleted: %s", path.c_str());
        ++counts->deleted;
      }
    }
  }
  return success;
}
}  // namespace

ActionSync::ActionSync() {
  type = TYPE_ACTION_SYNC;
  Core()->GetLanguage()->GetString(0x80, 0x33, &alias);
  Core()->GetLanguage()->GetString(0x80, 0x34, &description);
  SetOptionOnlyNewAndModified(TRUE);
}

// Copy assignment points the parent links at the source object. Load and Edit assign
// from short-lived locals, so the links this action already had are kept instead.
void ActionSync::AssignKeepingParents(const ActionSync& other) {
  ActionCopy* parent = mp_ceParentCopy;
  AdvancedFilter* filter_parent = mp_ceAdvancedFilterParentCopy;
  *this = other;
  mp_ceParentCopy = parent;
  mp_ceAdvancedFilterParentCopy = filter_parent;
}

bool ActionSync::HasSingleFolderPair() const {
  return m_ceSourceFolders.GetEntriesCount() == 1 && m_ceDestinationFolders.GetEntriesCount() == 1;
}

LPENTRY ActionSync::GetNewCopy() {
  return new ActionSync(*this);
}

// A false result stops the container from saving or loading the remaining entries,
// so an incomplete folder pair is rejected by the editor and when the action runs.
bool ActionSync::Save(picojson::object& object) {
  if (!ActionCopy::Save(object)) {
    return false;
  }
  object["sync_delete_extra"] = picojson::value(delete_extra_ != FALSE);
  object["sync_replace_read_only"] = picojson::value(replace_read_only_ != FALSE);
  return true;
}

bool ActionSync::Load(picojson::object& object) {
  ActionSync loaded;
  if (!loaded.ActionCopy::Load(object)) {
    return false;
  }
  loaded.delete_extra_ = picojson::getBool(object, "sync_delete_extra", true);
  loaded.replace_read_only_ = picojson::getBool(object, "sync_replace_read_only", false);
  AssignKeepingParents(loaded);
  return true;
}

BOOL ActionSync::StartAction(const Job* job) {
  FILETIME started;
  GetSystemTimeAsFileTime(&started);
  std::wstring source, target;
  bool success = false;
  SyncCounts counts;
  if (!HasSingleFolderPair()) {
    Logging::Error(L"Sync needs exactly one source and one target folder.");
  } else {
    FilesFolder* settings = dynamic_cast<FilesFolder*>(GetSourceFolders()->GetEntry(0));
    FilesFolder* destination = dynamic_cast<FilesFolder*>(GetDestinationFolders()->GetEntry(0));
    if (!settings || !destination || !OrdinaryPath(settings->GetAlias(), &source)) {
      Logging::Error(L"Sync: the source must be a full local or network path: %s", settings ? settings->GetAlias() : L"");
    } else if (!OrdinaryPath(destination->GetAlias(), &target)) {
      Logging::Error(L"Sync: the target must be a full local or network path: %s", destination->GetAlias());
    } else {
      Logging::Info(L"Sync %s to %s. Only changed files: %s, delete items only in target: %s, replace read-only: %s, .gitignore: %s.",
                    source.c_str(), target.c_str(), Logging::YesNo(GetOptionOnlyNewAndModified()), Logging::YesNo(GetDeleteExtra()),
                    Logging::YesNo(GetReplaceReadOnly()), Logging::YesNo(settings->GetFilters()->GetRespectGitIgnore()));
      success = Synchronize(this, settings, source, target, &counts, job);
      Logging::Info(L"Sync %s: %I64u copied, %I64u unchanged, %I64u deleted, %I64u failed.", target.c_str(), counts.copied, counts.unchanged,
                    counts.deleted, counts.failed);
    }
  }
  if (job && job->IsStopRequested()) {
    return FALSE;
  }
  CString format, message;
  Core()->GetLanguage()->GetString(0x40, success ? 0x11 : 0x10, &format);
  message.Format(format.GetString(), source.c_str(), target.c_str());
  Core()->GetMessages()->AddMessage(message, success ? MICON_DONE : MICON_ERROR);
  if (success) {
    CalculateFullBackup(&started);
    UpdateValues(&started);
  }
  return success ? TRUE : FALSE;
}

BOOL ActionSync::Edit(DWORD) {
  ActionSync draft(*this);
  if (RunEditor(&draft) != IDOK) {
    return FALSE;
  }
  AssignKeepingParents(draft);
  return TRUE;
}

INT_PTR ActionSync::RunEditor(ActionSync* draft) {
  ActionSyncDialog dialog(draft);
  return dialog.DoModal();
}
