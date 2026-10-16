#pragma once

#include <Windows.h>

#include <functional>
#include <string>

#include "engine/interfaces.h"

class ItemRoot;

namespace file_ops {
bool Cancelled();
std::function<bool()> CancellationProbe();
using FileInformationApi = BOOL(WINAPI*)(HANDLE, FILE_INFO_BY_HANDLE_CLASS, LPVOID, DWORD);

struct FailureDiagnostic {
  LPCWSTR stage;
  DWORD error;
  DWORD path_attributes;
  wchar_t path[MAX_PATH];
};

void ResetFailureDiagnostic();
FailureDiagnostic GetFailureDiagnostic();
bool Fail(LPCWSTR stage, const std::wstring& path, DWORD error = GetLastError());

struct ResourceUsage {
  size_t directory_handles;
  size_t peak_directory_handles;
  size_t copy_stream_handles;
  size_t peak_copy_stream_handles;
  bool directory_limit_exceeded;
};

ResourceUsage GetResourceUsage();
bool ReserveDirectory();
void ReleaseDirectory();
bool DirectoryBudgetAvailable();

class DirectoryBudget {
 public:

  explicit DirectoryBudget(size_t limit);
  ~DirectoryBudget();

 private:

  DirectoryBudget(const DirectoryBudget&) = delete;
  DirectoryBudget& operator=(const DirectoryBudget&) = delete;
  size_t previous_;
};

// One active file action across jobs, including aliases and shared ancestors.
// Keep this conservative until provider benchmarks justify finer concurrency.
class Operation {
 public:

  explicit Operation(const backup::engine::Cancellation* job);
  ~Operation();

  explicit operator bool() const {
    return acquired_ && !Cancelled();
  }

 private:

  Operation(const Operation&) = delete;
  Operation& operator=(const Operation&) = delete;
  const backup::engine::Cancellation* previous_;
  bool acquired_ = false;
};

enum class Checkpoint {
  temporary_name,
  temporary_copied,
  target_opened,
  before_prune,
  before_delete,
  directory_unlocked,
  before_disposition,
  scan_entry,
  copy_progress,
  output_published
};
using Observer = std::function<void(Checkpoint, const std::wstring&)>;

bool SameFile(const BY_HANDLE_FILE_INFORMATION& left, const BY_HANDLE_FILE_INFORMATION& right);
bool SameSnapshot(const BY_HANDLE_FILE_INFORMATION& expected, const BY_HANDLE_FILE_INFORMATION& actual);
bool SetAttributes(HANDLE file, DWORD attributes);
bool DeleteOpened(HANDLE file, FileInformationApi api = SetFileInformationByHandle);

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

  HANDLE release() {
    const HANDLE handle = handle_;
    handle_ = INVALID_HANDLE_VALUE;
    return handle;
  }

 private:

  HANDLE handle_;
  FileHandle(const FileHandle&) = delete;
  FileHandle& operator=(const FileHandle&) = delete;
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

  bool Allow(BOOL allow, bool deletion = false) {
    BY_HANDLE_FILE_INFORMATION info = {};
    if (!GetFileInformationByHandle(file_, &info)) {
      return false;
    }
    if (!deletion && (info.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT))) {
      SetLastError(ERROR_INVALID_DATA);
      return false;
    }
    if (!(info.dwFileAttributes & FILE_ATTRIBUTE_READONLY)) {
      return true;
    }
    // Attribute changes affect every hard link, including names in the source.
    if (!allow || (!(info.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && info.nNumberOfLinks != 1)) {
      SetLastError(ERROR_ACCESS_DENIED);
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

bool Within(const std::wstring& path, const std::wstring& parent);
std::wstring Join(const std::wstring& directory, const std::wstring& relative);
bool OrdinaryPath(LPCWSTR value, std::wstring* path);
bool ResolveGuarded(const std::wstring& path, ItemRoot* guards, std::wstring* canonical);
bool ReadIdentity(const std::wstring& path, BY_HANDLE_FILE_INFORMATION* info, bool allow_reparse = false);
bool DeleteSnapshot(const std::wstring& path,
                    const BY_HANDLE_FILE_INFORMATION& expected,
                    BOOL read_only,
                    const Observer& observe = Observer());
bool Parent(const std::wstring& path, std::wstring* parent);
bool DisjointDirectories(const std::wstring& source, const std::wstring& target);
bool EnsureDirectory(const std::wstring& path, ItemRoot* guards);
using FindFirstApi = HANDLE(WINAPI*)(LPCWSTR, FINDEX_INFO_LEVELS, LPVOID, FINDEX_SEARCH_OPS, LPVOID, DWORD);
HANDLE FindFirst(LPCWSTR pattern, WIN32_FIND_DATA* data, bool fast = true, FindFirstApi api = FindFirstFileExW);
bool RenameOutput(HANDLE file, FILE_RENAME_INFO* rename, DWORD size, FileInformationApi api = SetFileInformationByHandle);
bool RenameGuarded(HANDLE temporary, const std::wstring& target, ItemRoot* guards, bool* committed, const Observer& observe);
using CopyFileApi = BOOL(WINAPI*)(LPCWSTR, LPCWSTR, LPPROGRESS_ROUTINE, LPVOID, LPBOOL, DWORD);
bool CopyRegular(const std::wstring& source,
                 const std::wstring& target,
                 const BY_HANDLE_FILE_INFORMATION* expected,
                 BOOL only_changed,
                 BOOL read_only,
                 ItemRoot* guards,
                 const Observer& observe,
                 bool preserve_links = false,
                 bool verify_contents = false,
                 bool allow_decrypted = true,
                 CopyFileApi api = CopyFileExW);

// Exclusive, retained output handle for generated files and no-follow links.
class StagedFile {
 public:

  StagedFile() = default;
  ~StagedFile();
  bool Create(const std::wstring& target, const Observer& observe = Observer());
  bool Flush();
  bool Publish(const std::wstring& target, ItemRoot* guards, BOOL read_only, const Observer& observe = Observer());

  HANDLE get() const {
    return file_;
  }

  bool published() const {
    return published_;
  }

  const std::wstring& path() const {
    return path_;
  }

 private:

  StagedFile(const StagedFile&) = delete;
  StagedFile& operator=(const StagedFile&) = delete;
  HANDLE file_ = INVALID_HANDLE_VALUE;
  std::wstring path_;
  bool published_ = false;
};
}  // namespace file_ops
