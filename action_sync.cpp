#include "stdafx.h"

#include "action_sync.h"

#include <algorithm>
#include <cstddef>
#include <functional>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>

#include "action_sync_dialog.h"
#include "item_root.h"

namespace {
class FileHandle {
 public:

  explicit FileHandle(HANDLE handle) : handle_(handle) {
  }

  ~FileHandle() {
    const DWORD error = GetLastError();
    if (handle_ != INVALID_HANDLE_VALUE) {
      CloseHandle(handle_);
    }
    SetLastError(error);
  }

  HANDLE get() const {
    return handle_;
  }

  void close() {
    if (handle_ != INVALID_HANDLE_VALUE) {
      CloseHandle(handle_);
      handle_ = INVALID_HANDLE_VALUE;
    }
  }

 private:

  HANDLE handle_;
  FileHandle(const FileHandle&) = delete;
  FileHandle& operator=(const FileHandle&) = delete;
};

using Checkpoint = ActionSync::Checkpoint;
using Observer = std::function<void(Checkpoint, const std::wstring&)>;

bool SameFile(const BY_HANDLE_FILE_INFORMATION& left, const BY_HANDLE_FILE_INFORMATION& right) {
  return left.dwVolumeSerialNumber == right.dwVolumeSerialNumber && left.nFileIndexHigh == right.nFileIndexHigh &&
         left.nFileIndexLow == right.nFileIndexLow;
}

bool SetAttributes(HANDLE file, DWORD attributes) {
  FILE_BASIC_INFO basic = {};
  basic.FileAttributes = attributes ? attributes : FILE_ATTRIBUTE_NORMAL;
  return SetFileInformationByHandle(file, FileBasicInfo, &basic, sizeof(basic)) != FALSE;
}

bool DeleteOpened(HANDLE file) {
  FILE_DISPOSITION_INFO disposition = {TRUE};
  return SetFileInformationByHandle(file, FileDispositionInfo, &disposition, sizeof(disposition)) != FALSE;
}

// CopyFileEx creates the name exclusively and preserves native stream/metadata
// behavior. Retain its stream handles for flushing; subsequently reopen only an
// identity-checked, no-write/no-delete-sharing handle for publication/cleanup.
class TemporaryCopy {
 public:

  explicit TemporaryCopy(const std::wstring& path) : path_(path) {
  }

  ~TemporaryCopy() {
    const DWORD error = GetLastError();
    CloseStreams();
    if (!published_) {
      FileHandle file(Open());
      if (file.get() != INVALID_HANDLE_VALUE) {
        SetAttributes(file.get(), FILE_ATTRIBUTE_NORMAL);
        DeleteOpened(file.get());
      }
    }
    SetLastError(error);
  }

  bool Copy(const std::wstring& source) {
    const BOOL copied = CopyFileEx(
        source.c_str(), path_.c_str(), Progress, this, nullptr, COPY_FILE_FAIL_IF_EXISTS | COPY_FILE_ALLOW_DECRYPTED_DESTINATION);
    bool flushed = copied != FALSE && identified_;
    for (HANDLE stream : streams_) {
      if (!FlushFileBuffers(stream)) {
        flushed = false;
      }
    }
    CloseStreams();
    return flushed;
  }

  HANDLE Open() const {
    if (!identified_) {
      return INVALID_HANDLE_VALUE;
    }
    const HANDLE file = CreateFile(path_.c_str(),
                                   DELETE | FILE_READ_DATA | FILE_READ_ATTRIBUTES | FILE_WRITE_ATTRIBUTES,
                                   FILE_SHARE_READ,
                                   nullptr,
                                   OPEN_EXISTING,
                                   FILE_FLAG_OPEN_REPARSE_POINT,
                                   nullptr);
    BY_HANDLE_FILE_INFORMATION info = {};
    if (!GetFileInformationByHandle(file, &info) || !SameFile(info, identity_) || info.nNumberOfLinks != 1 ||
        (info.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT))) {
      if (file != INVALID_HANDLE_VALUE) {
        CloseHandle(file);
      }
      return INVALID_HANDLE_VALUE;
    }
    return file;
  }

  void Publish() {
    published_ = true;
  }

 private:

  static DWORD CALLBACK
  Progress(LARGE_INTEGER, LARGE_INTEGER, LARGE_INTEGER, LARGE_INTEGER, DWORD, DWORD reason, HANDLE, HANDLE destination, LPVOID context) {
    TemporaryCopy* copy = static_cast<TemporaryCopy*>(context);
    if (reason == CALLBACK_STREAM_SWITCH) {
      HANDLE retained = INVALID_HANDLE_VALUE;
      if (!DuplicateHandle(GetCurrentProcess(), destination, GetCurrentProcess(), &retained, 0, FALSE, DUPLICATE_SAME_ACCESS)) {
        return PROGRESS_CANCEL;
      }
      // Do not allow C++ exceptions to escape a Win32 callback.
      try {
        copy->streams_.push_back(retained);
      } catch (...) {
        CloseHandle(retained);
        return PROGRESS_CANCEL;
      }
      if (!copy->identified_) {
        copy->identified_ = GetFileInformationByHandle(destination, &copy->identity_) != FALSE;
        if (!copy->identified_) {
          return PROGRESS_CANCEL;
        }
      }
    }
    return PROGRESS_CONTINUE;
  }

  void CloseStreams() {
    for (HANDLE stream : streams_) {
      CloseHandle(stream);
    }
    streams_.clear();
  }

  std::wstring path_;
  BY_HANDLE_FILE_INFORMATION identity_ = {};
  std::vector<HANDLE> streams_;
  bool identified_ = false;
  bool published_ = false;
};

class ReadOnlyChange {
 public:

  explicit ReadOnlyChange(HANDLE file) : file_(file) {
  }

  ~ReadOnlyChange() {
    const DWORD error = GetLastError();
    if (changed_) {
      if (file_ != INVALID_HANDLE_VALUE) {
        SetAttributes(file_, original_);
      } else {
        FileHandle file(CreateFile(path_.c_str(),
                                   FILE_READ_ATTRIBUTES | FILE_WRITE_ATTRIBUTES,
                                   FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                                   nullptr,
                                   OPEN_EXISTING,
                                   FILE_FLAG_OPEN_REPARSE_POINT,
                                   nullptr));
        BY_HANDLE_FILE_INFORMATION info = {};
        if (GetFileInformationByHandle(file.get(), &info) && SameFile(info, identity_) &&
            !(info.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)) && info.nNumberOfLinks == 1) {
          SetAttributes(file.get(), original_);
        }
      }
    }
    SetLastError(error);
  }

  bool Allow(BOOL allow) {
    BY_HANDLE_FILE_INFORMATION info = {};
    if (!GetFileInformationByHandle(file_, &info) || (info.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT))) {
      return false;
    }
    if (!(info.dwFileAttributes & FILE_ATTRIBUTE_READONLY)) {
      return true;
    }
    // Attribute changes affect every hard link, including names in the source.
    if (!allow || info.nNumberOfLinks != 1) {
      return false;
    }
    original_ = info.dwFileAttributes;
    identity_ = info;
    changed_ = SetAttributes(file_, original_ & ~FILE_ATTRIBUTE_READONLY);
    return changed_;
  }

  void Commit() {
    changed_ = false;
  }

  void BeforeClose(const std::wstring& path) {
    path_ = path;
    file_ = INVALID_HANDLE_VALUE;
  }

 private:

  HANDLE file_;
  DWORD original_ = 0;
  bool changed_ = false;
  std::wstring path_;
  BY_HANDLE_FILE_INFORMATION identity_ = {};
};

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
bool ResolveGuarded(const std::wstring& path, ItemRoot* guards, std::wstring* canonical) {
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

bool ReadIdentity(const std::wstring& path, BY_HANDLE_FILE_INFORMATION* info) {
  FileHandle file(CreateFile(path.c_str(),
                             FILE_READ_ATTRIBUTES,
                             FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                             nullptr,
                             OPEN_EXISTING,
                             FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OPEN_REPARSE_POINT,
                             nullptr));
  if (file.get() == INVALID_HANDLE_VALUE || !GetFileInformationByHandle(file.get(), info)) {
    return false;
  }
  if ((info->dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) || !(info->nFileIndexHigh || info->nFileIndexLow)) {
    SetLastError(ERROR_INVALID_DATA);
    return false;
  }
  return true;
}

bool Parent(const std::wstring& path, std::wstring* parent) {
  wchar_t root[MAX_PATH] = {};
  wcscpy_s(root, path.c_str());
  if (!PathStripToRoot(root)) {
    return false;
  }
  std::wstring root_name(root);
  while (root_name.size() > 3 && root_name.back() == L'\\') {
    root_name.pop_back();
  }
  if (path.size() <= root_name.size()) {
    return false;
  }
  const size_t slash = path.rfind(L'\\');
  if (slash == std::wstring::npos) {
    return false;
  }
  *parent = path.substr(0, slash == 2 ? 3 : slash);
  return true;
}

bool DirectoryChain(const std::wstring& path, std::vector<BY_HANDLE_FILE_INFORMATION>* chain, bool* exists) {
  std::wstring ancestor(path);
  *exists = false;
  bool found = false;
  do {
    BY_HANDLE_FILE_INFORMATION info = {};
    if (ReadIdentity(ancestor, &info)) {
      if (!(info.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) {
        return false;
      }
      *exists = *exists || ancestor == path;
      found = true;
      chain->push_back(info);
    } else if (found || (GetLastError() != ERROR_FILE_NOT_FOUND && GetLastError() != ERROR_PATH_NOT_FOUND)) {
      return false;
    }
  } while (Parent(ancestor, &ancestor));
  return found;
}

// Provider aliases need not have equal final path strings. Compare the actual
// root against every existing ancestor on the opposite side as well.
bool DisjointDirectories(const std::wstring& source, const std::wstring& target) {
  std::vector<BY_HANDLE_FILE_INFORMATION> sources, targets;
  bool source_exists = false, target_exists = false;
  if (!DirectoryChain(source, &sources, &source_exists) || !source_exists || !DirectoryChain(target, &targets, &target_exists)) {
    return false;
  }
  for (const auto& ancestor : targets) {
    if (SameFile(sources.front(), ancestor)) {
      return false;
    }
  }
  if (target_exists) {
    for (const auto& ancestor : sources) {
      if (SameFile(targets.front(), ancestor)) {
        return false;
      }
    }
  }
  return true;
}

bool EnsureDirectory(const std::wstring& path, ItemRoot* guards) {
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
  BY_HANDLE_FILE_INFORMATION identity;

  bool directory() const {
    return (data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
  }
};

using Tree = std::map<std::wstring, Node, PathLess>;
using Paths = std::set<std::wstring, PathLess>;

bool Matches(const Node& expected, const BY_HANDLE_FILE_INFORMATION& actual) {
  if (!SameFile(expected.identity, actual) || expected.data.dwFileAttributes != actual.dwFileAttributes) {
    return false;
  }
  return expected.directory() ||
         (expected.data.nFileSizeHigh == actual.nFileSizeHigh && expected.data.nFileSizeLow == actual.nFileSizeLow &&
          CompareFileTime(&expected.data.ftLastWriteTime, &actual.ftLastWriteTime) == 0);
}

bool SameManifest(const Tree& first, const Tree& second) {
  if (first.size() != second.size()) {
    return false;
  }
  auto other = second.begin();
  for (const auto& node : first) {
    if (node.first != other->first || !Matches(node.second, other->second.identity)) {
      return false;
    }
    ++other;
  }
  return true;
}

bool Absent(const std::wstring& path) {
  return GetFileAttributes(path.c_str()) == INVALID_FILE_ATTRIBUTES &&
         (GetLastError() == ERROR_FILE_NOT_FOUND || GetLastError() == ERROR_PATH_NOT_FOUND);
}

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

bool Scan(const std::wstring& root, FilesFolder* settings, ItemRoot* guards, Tree* tree, Paths* exclusions) {
  std::vector<std::wstring> pending(1, L"");
  while (!pending.empty()) {
    const std::wstring relative = pending.back();
    pending.pop_back();
    const std::wstring path = relative.empty() ? root : Join(root, relative);
    if (!guards->LockDirectory(path.c_str())) {
      return false;
    }
    WIN32_FIND_DATA data = {};
    const HANDLE find = FindFirstFile(Join(path, L"*").c_str(), &data);
    if (find == INVALID_HANDLE_VALUE) {
      if (GetLastError() == ERROR_FILE_NOT_FOUND) {
        continue;
      }
      return false;
    }

    struct FindCloser {
      HANDLE handle;

      ~FindCloser() {
        FindClose(handle);
      }
    } closer = {find};

    do {
      if (CEFile::IsDots(data.cFileName)) {
        continue;
      }
      const std::wstring name(data.cFileName);
      if (name.back() == L'.' || name.back() == L' ') {
        return false;
      }
      const std::wstring key = relative.empty() ? name : Join(relative, name);
      if (Join(root, key).size() >= MAX_PATH) {
        return false;
      }
      const bool directory = (data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
      const bool match = (!directory || settings->GetFilters()->GetFlags()->GetFlag(enFILTERS_FOLDERS))
                             ? settings->GetFilters()->CheckThePath(&data) != FALSE
                             : true;
      if (!match || (directory && !settings->GetSubFolders())) {
        exclusions->insert(key);
        continue;
      }
      // Never follow a managed link, including file links and mount points. An
      // excluded link stays outside the mirror scope with its target untouched.
      if (data.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) {
        return false;
      }
      BY_HANDLE_FILE_INFORMATION identity = {};
      if (!ReadIdentity(Join(root, key), &identity) || !Matches(Node{data, identity}, identity) ||
          !tree->emplace(key, Node{data, identity}).second) {
        return false;
      }
      if (directory) {
        pending.push_back(key);
      }
    } while (FindNextFile(find, &data));
    if (GetLastError() != ERROR_NO_MORE_FILES) {
      return false;
    }
  }
  return true;
}

bool RenameGuarded(HANDLE temporary, const std::wstring& target, ItemRoot* guards) {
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
  if (directory.get() == INVALID_HANDLE_VALUE || temporary == INVALID_HANDLE_VALUE) {
    return false;
  }
  const size_t bytes = target.size() * sizeof(wchar_t);
  std::vector<BYTE> storage(sizeof(FILE_RENAME_INFO) + bytes, BYTE(0));
  FILE_RENAME_INFO* rename = reinterpret_cast<FILE_RENAME_INFO*>(storage.data());
  rename->ReplaceIfExists = TRUE;
  rename->FileNameLength = static_cast<DWORD>(bytes);
  memcpy(rename->FileName, target.c_str(), bytes);
  guards->UnlockDirectory(parent.c_str());
  const BOOL renamed = SetFileInformationByHandle(temporary, FileRenameInfo, rename, static_cast<DWORD>(storage.size()));
  const DWORD rename_error = GetLastError();
  const BOOL relocked = guards->LockDirectory(parent.c_str());
  if (!renamed) {
    SetLastError(rename_error);
  }
  return renamed && relocked;
}

bool CopyRegular(const std::wstring& source,
                 const std::wstring& target,
                 const Node& expected,
                 BOOL only_changed,
                 BOOL read_only,
                 ItemRoot* guards,
                 const Observer& observe) {
  FileHandle input(
      CreateFile(source.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT, nullptr));
  BY_HANDLE_FILE_INFORMATION info = {};
  if (!GetFileInformationByHandle(input.get(), &info) || !Matches(expected, info) ||
      (info.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT))) {
    return false;
  }
  if (only_changed) {
    BY_HANDLE_FILE_INFORMATION existing = {};
    if (ReadIdentity(target, &existing) && existing.nNumberOfLinks == 1 && !(existing.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) &&
        existing.nFileSizeHigh == info.nFileSizeHigh && existing.nFileSizeLow == info.nFileSizeLow &&
        CompareFileTime(&existing.ftLastWriteTime, &info.ftLastWriteTime) == 0) {
      return true;
    }
  }
  const std::wstring parent = target.substr(0, target.rfind(L'\\'));
  GUID unique = {};
  if (FAILED(CoCreateGuid(&unique))) {
    return false;
  }
  wchar_t suffix[32] = {};
  swprintf_s(suffix, L"bts%08lx.tmp", unique.Data1);
  const std::wstring temporary = Join(parent, suffix);
  if (temporary.size() >= MAX_PATH) {
    return false;
  }
  observe(Checkpoint::temporary_name, temporary);
  TemporaryCopy copy(temporary);
  if (!copy.Copy(source)) {
    return false;
  }
  observe(Checkpoint::temporary_copied, temporary);
  FileHandle output(copy.Open());
  if (output.get() == INVALID_HANDLE_VALUE) {
    return false;
  }
  // All native reads are complete. Release the source's no-delete handle so an
  // existing target hard link to this very file can be unlinked by replacement.
  input.close();
  // A target is never opened for data writes. Replacement unlinks its old name,
  // so even an ordinary hard link to a source file cannot overwrite the source.
  FileHandle existing_target(CreateFile(target.c_str(),
                                        FILE_READ_ATTRIBUTES | (read_only ? FILE_WRITE_ATTRIBUTES : 0),
                                        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                                        nullptr,
                                        OPEN_EXISTING,
                                        FILE_FLAG_OPEN_REPARSE_POINT,
                                        nullptr));
  if (existing_target.get() == INVALID_HANDLE_VALUE) {
    if (GetLastError() != ERROR_FILE_NOT_FOUND && GetLastError() != ERROR_PATH_NOT_FOUND) {
      return false;
    }
    if (!RenameGuarded(output.get(), target, guards)) {
      return false;
    }
  } else {
    ReadOnlyChange change(existing_target.get());
    observe(Checkpoint::target_opened, target);
    if (!change.Allow(read_only)) {
      return false;
    }
    change.BeforeClose(target);
    existing_target.close();
    if (!RenameGuarded(output.get(), target, guards)) {
      return false;
    }
    change.Commit();
  }
  copy.Publish();
  return true;
}

bool Synchronize(
    ActionSync* action, FilesFolder* settings, const std::wstring& source, const std::wstring& target, const Observer& observe) {
  ItemRoot source_guards, target_guards;
  const DWORD attributes = GetFileAttributes(source.c_str());
  std::wstring source_name, target_name;
  if (attributes == INVALID_FILE_ATTRIBUTES || !(attributes & FILE_ATTRIBUTE_DIRECTORY) ||
      !ResolveGuarded(source, &source_guards, &source_name) || !ResolveGuarded(target, &target_guards, &target_name) ||
      !DisjointDirectories(source, target) || Within(source_name, target_name) || Within(target_name, source_name)) {
    return false;
  }
  Tree sources, targets;
  Paths excluded_sources, excluded_targets;
  if (!Scan(source, settings, &source_guards, &sources, &excluded_sources)) {
    return false;
  }
  const DWORD target_attributes = GetFileAttributes(target.c_str());
  if (target_attributes != INVALID_FILE_ATTRIBUTES) {
    if (!Scan(target, settings, &target_guards, &targets, &excluded_targets)) {
      return false;
    }
  } else if (GetLastError() != ERROR_FILE_NOT_FOUND && GetLastError() != ERROR_PATH_NOT_FOUND) {
    return false;
  }
  for (const auto& node : sources) {
    const auto existing = targets.find(node.first);
    if (Protected(node.first, excluded_targets) || (existing != targets.end() && existing->second.directory() != node.second.directory())) {
      return false;
    }
  }
  if (!EnsureDirectory(target, &target_guards)) {
    return false;
  }
  bool success = true;
  for (const auto& node : sources) {
    const std::wstring destination = Join(target, node.first);
    if (node.second.directory()) {
      if (!EnsureDirectory(destination, &target_guards)) {
        return false;
      }
    } else if (!CopyRegular(Join(source, node.first),
                            destination,
                            node.second,
                            !action->DoFullBackup(),
                            action->GetReplaceReadOnly(),
                            &target_guards,
                            observe)) {
      success = false;
    }
  }
  // Incomplete copies must not cause destructive pruning of the old target.
  if (!success || !action->GetDeleteExtra()) {
    return success;
  }
  observe(Checkpoint::before_prune, target);
  Tree current_sources;
  Paths current_exclusions;
  if (!DisjointDirectories(source, target) || !Scan(source, settings, &source_guards, &current_sources, &current_exclusions) ||
      !SameManifest(sources, current_sources) || excluded_sources != current_exclusions) {
    return false;
  }
  for (auto node = targets.rbegin(); node != targets.rend(); ++node) {
    if (sources.count(node->first) || Protected(node->first, excluded_sources)) {
      continue;
    }
    if (ContainsExcluded(node->first, excluded_sources) || ContainsExcluded(node->first, excluded_targets)) {
      continue;
    }
    const std::wstring path = Join(target, node->first);
    observe(Checkpoint::before_delete, path);
    // Never prune a name which now has a source counterpart. The rescan above
    // also catches broader changes before the first destructive operation.
    const std::wstring counterpart = Join(source, node->first);
    if (!Absent(counterpart)) {
      return false;
    }
    if (node->second.directory()) {
      target_guards.UnlockDirectory(path.c_str());
      observe(Checkpoint::directory_unlocked, path);
      FileHandle directory(CreateFile(path.c_str(),
                                      DELETE | FILE_LIST_DIRECTORY | FILE_READ_ATTRIBUTES,
                                      FILE_SHARE_READ,
                                      nullptr,
                                      OPEN_EXISTING,
                                      FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OPEN_REPARSE_POINT,
                                      nullptr));
      BY_HANDLE_FILE_INFORMATION identity = {};
      if (!GetFileInformationByHandle(directory.get(), &identity) || !Matches(node->second, identity) || !Absent(counterpart) ||
          !DeleteOpened(directory.get())) {
        return false;
      }
    } else {
      FileHandle file(
          CreateFile(path.c_str(),
                     DELETE | FILE_READ_DATA | FILE_READ_ATTRIBUTES | (action->GetReplaceReadOnly() ? FILE_WRITE_ATTRIBUTES : 0),
                     FILE_SHARE_READ,
                     nullptr,
                     OPEN_EXISTING,
                     FILE_FLAG_OPEN_REPARSE_POINT,
                     nullptr));
      ReadOnlyChange change(file.get());
      observe(Checkpoint::target_opened, path);
      BY_HANDLE_FILE_INFORMATION identity = {};
      if (!GetFileInformationByHandle(file.get(), &identity) || !Matches(node->second, identity) || !Absent(counterpart) ||
          !change.Allow(action->GetReplaceReadOnly()) || !DeleteOpened(file.get())) {
        return false;
      } else {
        change.Commit();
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
  itemName = alias;
  SetOptionOnlyNewAndModified(TRUE);
}

ActionSync::ActionSync(const ActionSync& other) : ActionSync() {
  *this = other;
}

bool ActionSync::HasSingleFolderPair() const {
  return m_ceSourceFolders.GetEntriesCount() == 1 && m_ceDestinationFolders.GetEntriesCount() == 1 &&
         dynamic_cast<const FilesFolder*>(m_ceSourceFolders.GetEntry(0)) &&
         dynamic_cast<const FilesFolder*>(m_ceDestinationFolders.GetEntry(0));
}

LPENTRY ActionSync::GetNewCopy() {
  return new ActionSync(*this);
}

bool ActionSync::Save(picojson::object& object) {
  if (!HasSingleFolderPair() || !ActionCopy::Save(object)) {
    return false;
  }
  object["sync_delete_extra"] = picojson::value(delete_extra_ != FALSE);
  object["sync_replace_read_only"] = picojson::value(replace_read_only_ != FALSE);
  return true;
}

bool ActionSync::Load(picojson::object& object) {
  ActionSync loaded;
  if (!picojson::ValidateEntryFields(object) || !loaded.ActionCopy::Load(object) || !loaded.HasSingleFolderPair()) {
    return false;
  }
  loaded.delete_extra_ = picojson::getBool(object, "sync_delete_extra", true);
  loaded.replace_read_only_ = picojson::getBool(object, "sync_replace_read_only", false);
  *this = loaded;
  return true;
}

BOOL ActionSync::StartAction(const Job*) {
  FILETIME started;
  GetSystemTimeAsFileTime(&started);
  CalculateFullBackup(&started);
  std::wstring source, target;
  bool success = false;
  if (HasSingleFolderPair()) {
    FilesFolder* settings = dynamic_cast<FilesFolder*>(GetSourceFolders()->GetEntry(0));
    FilesFolder* destination = dynamic_cast<FilesFolder*>(GetDestinationFolders()->GetEntry(0));
    if (settings && destination && OrdinaryPath(settings->GetAlias(), &source) && OrdinaryPath(destination->GetAlias(), &target)) {
      success = Synchronize(this, settings, source, target, [this](Checkpoint point, const std::wstring& path) {
        OnCheckpoint(point, path);
      });
    }
  }
  CString format, message;
  Core()->GetLanguage()->GetString(0x40, success ? 0x11 : 0x10, &format);
  message.Format(format.GetString(), source.c_str(), target.c_str());
  Core()->GetMessages()->AddMessage(message, success ? MICON_DONE : MICON_ERROR);
  if (success) {
    UpdateValues(&started);
  }
  return success ? TRUE : FALSE;
}

BOOL ActionSync::Edit(DWORD) {
  const ProgressBinding progress = CaptureProgress();
  ActionSync draft(*this);
  if (RunEditor(&draft) != IDOK || !draft.HasSingleFolderPair()) {
    return FALSE;
  }
  *this = draft;
  RestoreProgress(progress);
  return TRUE;
}

INT_PTR ActionSync::RunEditor(ActionSync* draft) {
  ActionSyncDialog dialog(draft);
  return dialog.DoModal();
}
