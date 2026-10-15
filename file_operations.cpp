#include "stdafx.h"

#include "file_operations.h"

#include <winioctl.h>

#include <algorithm>
#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <mutex>
#include <vector>

#include "item_root.h"
#include "job.h"

namespace file_ops {
namespace {
std::mutex operation_mutex;
std::condition_variable operation_changed;
bool operation_active = false;
// MSVC TLS preserves the v120 source baseline (standard thread_local is newer).
__declspec(thread) const Job* current_job = nullptr;
__declspec(thread) unsigned int operation_depth = 0;
__declspec(thread) size_t directory_limit = 16384;
__declspec(thread) size_t directory_count = 0;
__declspec(thread) size_t directory_peak = 0;
__declspec(thread) size_t copy_stream_count = 0;
__declspec(thread) size_t copy_stream_peak = 0;
__declspec(thread) bool directory_exceeded = false;
__declspec(thread) FailureDiagnostic last_failure = {};
}  // namespace

void ResetFailureDiagnostic() {
  last_failure = FailureDiagnostic();
}

FailureDiagnostic GetFailureDiagnostic() {
  return last_failure;
}

bool Fail(LPCWSTR stage, const std::wstring& path, DWORD error) {
  last_failure.stage = stage;
  last_failure.error = error ? error : ERROR_INVALID_DATA;
  wcsncpy_s(last_failure.path, path.c_str(), _TRUNCATE);
  last_failure.path_attributes = GetFileAttributes(path.c_str());
  SetLastError(last_failure.error);
  return false;
}

ResourceUsage GetResourceUsage() {
  ResourceUsage result = {directory_count, directory_peak, copy_stream_count, copy_stream_peak, directory_exceeded};
  return result;
}

DirectoryBudget::DirectoryBudget(size_t limit) : previous_(directory_limit) {
  directory_limit = limit;
}

DirectoryBudget::~DirectoryBudget() {
  directory_limit = previous_;
}

bool DirectoryBudgetAvailable() {
  if (directory_count < directory_limit)
    return true;
  if (!directory_exceeded && Core()) {
    CString message;
    Core()->GetLanguage()->GetString(0x00, 0x38, &message);
    Core()->GetMessages()->AddMessage(message, MICON_ERROR);
  }
  directory_exceeded = true;
  SetLastError(ERROR_NOT_ENOUGH_QUOTA);
  return false;
}

bool ReserveDirectory() {
  if (!DirectoryBudgetAvailable())
    return false;
  directory_peak = std::max(directory_peak, ++directory_count);
  return true;
}

void ReleaseDirectory() {
  if (directory_count)
    --directory_count;
}

bool Cancelled() {
  if (current_job && current_job->IsCancelled()) {
    SetLastError(ERROR_CANCELLED);
    return true;
  }
  return false;
}

std::function<bool()> CancellationProbe() {
  const Job* job = current_job;
  return [job] {
    if (job && job->IsCancelled()) {
      SetLastError(ERROR_CANCELLED);
      return true;
    }
    return false;
  };
}

Operation::Operation(const Job* job) : previous_(current_job) {
  current_job = job ? job : previous_;
  if (operation_depth) {
    ++operation_depth;
    acquired_ = true;
    return;
  }
  ResetFailureDiagnostic();
  directory_peak = directory_count;
  copy_stream_peak = copy_stream_count;
  directory_exceeded = false;
  std::unique_lock<std::mutex> lock(operation_mutex);
  while (operation_active && !Cancelled())
    operation_changed.wait_for(lock, std::chrono::milliseconds(25));
  if (!Cancelled()) {
    operation_active = acquired_ = true;
    ++operation_depth;
  }
}

Operation::~Operation() {
  if (acquired_ && --operation_depth == 0) {
    std::lock_guard<std::mutex> lock(operation_mutex);
    operation_active = false;
    operation_changed.notify_all();
  }
  current_job = previous_;
}

void Notify(const Observer& observe, Checkpoint point, const std::wstring& path) {
  if (observe) {
    observe(point, path);
  }
}

bool TemporaryName(const std::wstring& target, std::wstring* temporary) {
  GUID unique = {};
  if (FAILED(CoCreateGuid(&unique))) {
    return false;
  }
  wchar_t suffix[32] = {};
  swprintf_s(suffix, L"bts%08lx.tmp", unique.Data1);
  std::wstring parent;
  if (!Parent(target, &parent)) {
    return false;
  }
  *temporary = Join(parent, suffix);
  return temporary->size() < MAX_PATH;
}

bool SameFile(const BY_HANDLE_FILE_INFORMATION& left, const BY_HANDLE_FILE_INFORMATION& right) {
  return left.dwVolumeSerialNumber == right.dwVolumeSerialNumber && left.nFileIndexHigh == right.nFileIndexHigh &&
         left.nFileIndexLow == right.nFileIndexLow;
}

bool SetAttributes(HANDLE file, DWORD attributes) {
  FILE_BASIC_INFO basic = {};
  const DWORD writable = attributes & ~(FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT | FILE_ATTRIBUTE_SPARSE_FILE |
                                        FILE_ATTRIBUTE_COMPRESSED | FILE_ATTRIBUTE_ENCRYPTED);
  basic.FileAttributes = writable ? writable : FILE_ATTRIBUTE_NORMAL;
  return SetFileInformationByHandle(file, FileBasicInfo, &basic, sizeof(basic)) != FALSE;
}

bool UnsupportedInformation(DWORD error) {
  return error == ERROR_INVALID_PARAMETER || error == ERROR_NOT_SUPPORTED || error == ERROR_INVALID_FUNCTION ||
         error == ERROR_CALL_NOT_IMPLEMENTED;
}

bool DeleteOpened(HANDLE file, FileInformationApi api) {
  FILE_DISPOSITION_INFO_EX extended = {};
  extended.Flags = FILE_DISPOSITION_FLAG_DELETE | FILE_DISPOSITION_FLAG_POSIX_SEMANTICS;
  if (api(file, FileDispositionInfoEx, &extended, sizeof(extended)))
    return true;
  const DWORD error = GetLastError();
  if (!UnsupportedInformation(error)) {
    SetLastError(error);
    return false;
  }
  // Owned temporary cleanup must still run when the enclosing job is cancelled.
  FILE_DISPOSITION_INFO disposition = {TRUE};
  return api(file, FileDispositionInfo, &disposition, sizeof(disposition)) != FALSE;
}

bool SameSnapshot(const BY_HANDLE_FILE_INFORMATION& expected, const BY_HANDLE_FILE_INFORMATION& actual) {
  return SameFile(expected, actual) && expected.dwFileAttributes == actual.dwFileAttributes &&
         ((expected.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) ||
          (expected.nFileSizeHigh == actual.nFileSizeHigh && expected.nFileSizeLow == actual.nFileSizeLow &&
           CompareFileTime(&expected.ftLastWriteTime, &actual.ftLastWriteTime) == 0));
}

// CopyFileEx creates the name exclusively and preserves native stream/metadata
// behavior. Retain its stream handles for flushing; subsequently reopen only an
// identity-checked, no-write/no-delete-sharing handle for publication/cleanup.
class TemporaryCopy {
 public:

  TemporaryCopy(const std::wstring& path, const Observer& observe) : path_(path), observe_(observe) {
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

  bool Copy(const std::wstring& source, bool allow_decrypted, CopyFileApi api) {
    // FAIL_IF_EXISTS alone follows an existing dangling destination symlink.
    const DWORD flags = COPY_FILE_FAIL_IF_EXISTS | COPY_FILE_COPY_SYMLINK | (allow_decrypted ? COPY_FILE_ALLOW_DECRYPTED_DESTINATION : 0);
    const BOOL copied = api(source.c_str(), path_.c_str(), Progress, this, nullptr, flags);
    const DWORD copy_error = GetLastError();
    const bool flushed = CloseStreams(true);
    if (!copied)
      SetLastError(copy_error);
    return copied != FALSE && identified_ && flushed;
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

  bool Publish(HANDLE output, const std::wstring& target, ItemRoot* guards, BOOL read_only);

 private:

  static DWORD CALLBACK
  Progress(LARGE_INTEGER, LARGE_INTEGER, LARGE_INTEGER, LARGE_INTEGER, DWORD, DWORD reason, HANDLE, HANDLE destination, LPVOID context) {
    TemporaryCopy* copy = static_cast<TemporaryCopy*>(context);
    if (Cancelled())
      return PROGRESS_CANCEL;
    if (reason == CALLBACK_STREAM_SWITCH) {
      if (!copy->CloseStreams(true))
        return PROGRESS_CANCEL;
      HANDLE retained = INVALID_HANDLE_VALUE;
      if (!DuplicateHandle(GetCurrentProcess(), destination, GetCurrentProcess(), &retained, 0, FALSE, DUPLICATE_SAME_ACCESS)) {
        return PROGRESS_CANCEL;
      }
      // Do not allow C++ exceptions to escape a Win32 callback.
      try {
        copy->streams_.push_back(retained);
        copy_stream_peak = std::max(copy_stream_peak, ++copy_stream_count);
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
    try {
      Notify(copy->observe_, Checkpoint::copy_progress, copy->path_);
    } catch (...) {
      return PROGRESS_CANCEL;
    }
    return Cancelled() ? PROGRESS_CANCEL : PROGRESS_CONTINUE;
  }

  bool CloseStreams(bool flush = false) {
    bool success = true;
    DWORD error = 0;
    for (HANDLE stream : streams_) {
      if (flush && !FlushFileBuffers(stream)) {
        error = GetLastError();
        success = false;
      }
      if (!CloseHandle(stream)) {
        error = GetLastError();
        success = false;
      }
      --copy_stream_count;
    }
    streams_.clear();
    if (!success)
      SetLastError(error ? error : ERROR_WRITE_FAULT);
    return success;
  }

  std::wstring path_;
  Observer observe_;
  BY_HANDLE_FILE_INFORMATION identity_ = {};
  std::vector<HANDLE> streams_;
  bool identified_ = false;
  bool published_ = false;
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

bool ReadIdentity(const std::wstring& path, BY_HANDLE_FILE_INFORMATION* info, bool allow_reparse) {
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
  if ((!allow_reparse && (info->dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT)) || !(info->nFileIndexHigh || info->nFileIndexLow)) {
    SetLastError(ERROR_INVALID_DATA);
    return false;
  }
  return true;
}

bool DeleteSnapshot(const std::wstring& path, const BY_HANDLE_FILE_INFORMATION& expected, BOOL read_only, const Observer& observe) {
  if (Cancelled())
    return false;
  FileHandle file(CreateFile(path.c_str(),
                             DELETE | FILE_READ_DATA | FILE_READ_ATTRIBUTES | (read_only ? FILE_WRITE_ATTRIBUTES : 0),
                             FILE_SHARE_READ,
                             nullptr,
                             OPEN_EXISTING,
                             FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OPEN_REPARSE_POINT,
                             nullptr));
  BY_HANDLE_FILE_INFORMATION actual = {};
  if (file.get() == INVALID_HANDLE_VALUE || !GetFileInformationByHandle(file.get(), &actual)) {
    return false;
  }
  if (!SameSnapshot(expected, actual)) {
    SetLastError(ERROR_FILE_INVALID);
    return false;
  }
  ReadOnlyChange change(file.get());
  Notify(observe, Checkpoint::target_opened, path);
  if (!change.Allow(read_only, true)) {
    return false;
  }
  Notify(observe, Checkpoint::before_disposition, path);
  if (Cancelled() || !DeleteOpened(file.get())) {
    return false;
  }
  change.Commit();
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
    if (Cancelled())
      return false;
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
    if (Cancelled() || !DirectoryBudgetAvailable())
      return false;
    if ((!CreateDirectory(i->c_str(), nullptr) && GetLastError() != ERROR_ALREADY_EXISTS) || !guards->LockDirectory(i->c_str())) {
      return false;
    }
  }
  return guards->LockDirectory(path.c_str()) != FALSE;
}

HANDLE FindFirst(LPCWSTR pattern, WIN32_FIND_DATA* data, bool fast, FindFirstApi api) {
  const auto unsupported = [](DWORD error) {
    return error == ERROR_INVALID_PARAMETER || error == ERROR_NOT_SUPPORTED || error == ERROR_INVALID_FUNCTION ||
           error == ERROR_CALL_NOT_IMPLEMENTED;
  };
  if (fast) {
    HANDLE found = api(pattern, FindExInfoBasic, data, FindExSearchNameMatch, nullptr, FIND_FIRST_EX_LARGE_FETCH);
    if (found != INVALID_HANDLE_VALUE || !unsupported(GetLastError()))
      return found;
    found = api(pattern, FindExInfoBasic, data, FindExSearchNameMatch, nullptr, 0);
    if (found != INVALID_HANDLE_VALUE || !unsupported(GetLastError()))
      return found;
  }
  // Vista and providers lacking the optional levels/flags keep ordinary semantics.
  return api(pattern, FindExInfoStandard, data, FindExSearchNameMatch, nullptr, 0);
}

bool RenameOutput(HANDLE file, FILE_RENAME_INFO* rename, DWORD size, FileInformationApi api) {
  if (Cancelled())
    return false;
  rename->Flags = FILE_RENAME_FLAG_REPLACE_IF_EXISTS | FILE_RENAME_FLAG_POSIX_SEMANTICS;
  if (api(file, FileRenameInfoEx, rename, size))
    return true;
  const DWORD error = GetLastError();
  // Early Windows 10 builds and some providers do not implement this class.
  // An access/sharing failure is real; never retry it with weaker semantics.
  if (!UnsupportedInformation(error)) {
    SetLastError(error);
    return false;
  }
  if (Cancelled())
    return false;
  rename->Flags = 0;
  rename->ReplaceIfExists = TRUE;
  return api(file, FileRenameInfo, rename, size) != FALSE;
}

bool RenameGuarded(HANDLE temporary, const std::wstring& target, ItemRoot* guards, bool* committed, const Observer& observe) {
  std::wstring parent;
  if (!Parent(target, &parent)) {
    return false;
  }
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
    return Fail(L"rename_parent_open", target);
  }
  const size_t bytes = target.size() * sizeof(wchar_t);
  std::vector<BYTE> storage(sizeof(FILE_RENAME_INFO) + bytes, BYTE(0));
  FILE_RENAME_INFO* rename = reinterpret_cast<FILE_RENAME_INFO*>(storage.data());
  rename->FileNameLength = static_cast<DWORD>(bytes);
  memcpy(rename->FileName, target.c_str(), bytes);
  guards->UnlockDirectory(parent.c_str());
  const BOOL renamed = RenameOutput(temporary, rename, static_cast<DWORD>(storage.size()));
  const DWORD rename_error = GetLastError();
  if (renamed) {
    // The previous target has already been replaced. Cleanup must retain this
    // file even if notification, cancellation or guard recovery now fails.
    *committed = true;
    Notify(observe, Checkpoint::output_published, target);
  }
  const BOOL relocked = guards->LockDirectory(parent.c_str());
  if (!renamed)
    return Fail(L"native_rename", target, rename_error);
  if (!relocked)
    return Fail(L"rename_parent_relock", target);
  return true;
}

bool PublishTemporary(
    HANDLE output, const std::wstring& target, ItemRoot* guards, BOOL read_only, const Observer& observe, bool* committed) {
  if (Cancelled())
    return false;
  FileHandle existing_target(CreateFile(target.c_str(),
                                        FILE_READ_ATTRIBUTES | (read_only ? FILE_WRITE_ATTRIBUTES : 0),
                                        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                                        nullptr,
                                        OPEN_EXISTING,
                                        FILE_FLAG_OPEN_REPARSE_POINT,
                                        nullptr));
  if (existing_target.get() == INVALID_HANDLE_VALUE) {
    if (GetLastError() != ERROR_FILE_NOT_FOUND && GetLastError() != ERROR_PATH_NOT_FOUND) {
      return Fail(L"target_metadata_open", target);
    }
    return RenameGuarded(output, target, guards, committed, observe);
  }
  ReadOnlyChange change(existing_target.get());
  Notify(observe, Checkpoint::target_opened, target);
  if (Cancelled() || !change.Allow(read_only)) {
    return Fail(L"target_policy", target);
  }
  change.BeforeClose(target);
  existing_target.close();
  const bool success = RenameGuarded(output, target, guards, committed, observe);
  if (*committed)
    change.Commit();
  return success;
}

bool TemporaryCopy::Publish(HANDLE output, const std::wstring& target, ItemRoot* guards, BOOL read_only) {
  return PublishTemporary(output, target, guards, read_only, observe_, &published_);
}

StagedFile::~StagedFile() {
  const DWORD error = GetLastError();
  if (file_ != INVALID_HANDLE_VALUE) {
    if (!published_) {
      SetAttributes(file_, FILE_ATTRIBUTE_NORMAL);
      DeleteOpened(file_);
    }
    CloseHandle(file_);
  }
  SetLastError(error);
}

bool StagedFile::Create(const std::wstring& target, const Observer& observe) {
  if (Cancelled() || file_ != INVALID_HANDLE_VALUE || !TemporaryName(target, &path_)) {
    return false;
  }
  Notify(observe, Checkpoint::temporary_name, path_);
  if (Cancelled())
    return false;
  file_ = CreateFile(path_.c_str(),
                     GENERIC_READ | GENERIC_WRITE | DELETE,
                     FILE_SHARE_READ,
                     nullptr,
                     CREATE_NEW,
                     FILE_ATTRIBUTE_NORMAL | FILE_FLAG_OPEN_REPARSE_POINT,
                     nullptr);
  return file_ != INVALID_HANDLE_VALUE;
}

bool StagedFile::Flush() {
  return FlushFileBuffers(file_) != FALSE;
}

bool StagedFile::Publish(const std::wstring& target, ItemRoot* guards, BOOL read_only, const Observer& observe) {
  return PublishTemporary(file_, target, guards, read_only, observe, &published_);
}

bool CopyLink(HANDLE source,
              const BY_HANDLE_FILE_INFORMATION& info,
              const std::wstring& target,
              BOOL read_only,
              ItemRoot* guards,
              const Observer& observe) {
  std::vector<BYTE> reparse(MAXIMUM_REPARSE_DATA_BUFFER_SIZE, BYTE(0));
  DWORD size = 0;
  if (!DeviceIoControl(source, FSCTL_GET_REPARSE_POINT, nullptr, 0, reparse.data(), static_cast<DWORD>(reparse.size()), &size, nullptr) ||
      size < 8 || *reinterpret_cast<const DWORD*>(reparse.data()) != IO_REPARSE_TAG_SYMLINK) {
    return false;
  }
  StagedFile output;
  if (!output.Create(target, observe) ||
      !DeviceIoControl(output.get(), FSCTL_SET_REPARSE_POINT, reparse.data(), size, nullptr, 0, &size, nullptr) ||
      !SetFileTime(output.get(), &info.ftCreationTime, &info.ftLastAccessTime, &info.ftLastWriteTime) ||
      !SetAttributes(output.get(), info.dwFileAttributes & ~FILE_ATTRIBUTE_REPARSE_POINT) || !output.Flush()) {
    return false;
  }
  Notify(observe, Checkpoint::temporary_copied, output.path());
  return output.Publish(target, guards, read_only, observe);
}

// A verified skip must also account for named streams. If either file has
// streams (or a provider cannot enumerate them), recopy the complete file with
// CopyFileEx instead of declaring equal from only its primary data stream.
bool OnlyPrimaryStream(const std::wstring& path) {
  WIN32_FIND_STREAM_DATA data = {};
  const HANDLE find = FindFirstStreamW(path.c_str(), FindStreamInfoStandard, &data, 0);
  if (find == INVALID_HANDLE_VALUE)
    return false;
  const bool primary = wcscmp(data.cStreamName, L"::$DATA") == 0;
  const BOOL another = FindNextStreamW(find, &data);
  const DWORD error = GetLastError();
  FindClose(find);
  return primary && !another && error == ERROR_HANDLE_EOF;
}

bool EqualContents(HANDLE source, const std::wstring& source_path, const std::wstring& target, const BY_HANDLE_FILE_INFORMATION& expected) {
  FileHandle file(CreateFile(target.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT, nullptr));
  BY_HANDLE_FILE_INFORMATION actual = {};
  if (file.get() == INVALID_HANDLE_VALUE || !GetFileInformationByHandle(file.get(), &actual) || !SameSnapshot(expected, actual) ||
      actual.nNumberOfLinks != 1 || (actual.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)) ||
      !OnlyPrimaryStream(source_path) || !OnlyPrimaryStream(target))
    return false;
  std::vector<BYTE> left(64 * 1024), right(left.size());
  for (;;) {
    if (Cancelled())
      return false;
    DWORD read_left = 0, read_right = 0;
    if (!ReadFile(source, left.data(), static_cast<DWORD>(left.size()), &read_left, nullptr) ||
        !ReadFile(file.get(), right.data(), static_cast<DWORD>(right.size()), &read_right, nullptr) || read_left != read_right ||
        memcmp(left.data(), right.data(), read_left) != 0)
      return false;
    if (!read_left)
      return true;
  }
}

bool CopyRegular(const std::wstring& source,
                 const std::wstring& target,
                 const BY_HANDLE_FILE_INFORMATION* expected,
                 BOOL only_changed,
                 BOOL read_only,
                 ItemRoot* guards,
                 const Observer& observe,
                 bool preserve_links,
                 bool verify_contents,
                 bool allow_decrypted,
                 CopyFileApi api) {
  FileHandle input(
      CreateFile(source.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT, nullptr));
  BY_HANDLE_FILE_INFORMATION info = {};
  if (input.get() == INVALID_HANDLE_VALUE)
    return Fail(L"source_open", source);
  if (!GetFileInformationByHandle(input.get(), &info))
    return Fail(L"source_metadata", source);
  if ((expected && !SameSnapshot(*expected, info)) || (info.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) {
    return Fail(L"source_snapshot", source, ERROR_FILE_INVALID);
  }
  if (info.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) {
    return preserve_links && CopyLink(input.get(), info, target, read_only, guards, observe);
  }
  if (only_changed) {
    BY_HANDLE_FILE_INFORMATION existing = {};
    if (ReadIdentity(target, &existing) && existing.nNumberOfLinks == 1 && !(existing.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) &&
        existing.nFileSizeHigh == info.nFileSizeHigh && existing.nFileSizeLow == info.nFileSizeLow &&
        CompareFileTime(&existing.ftLastWriteTime, &info.ftLastWriteTime) == 0 &&
        (!verify_contents || EqualContents(input.get(), source, target, existing))) {
      return true;
    }
  }
  std::wstring temporary;
  if (!TemporaryName(target, &temporary)) {
    return false;
  }
  Notify(observe, Checkpoint::temporary_name, temporary);
  TemporaryCopy copy(temporary, observe);
  if (Cancelled() || !copy.Copy(source, allow_decrypted, api)) {
    return Fail(L"native_copy_or_flush", target);
  }
  Notify(observe, Checkpoint::temporary_copied, temporary);
  FileHandle output(copy.Open());
  if (output.get() == INVALID_HANDLE_VALUE) {
    return Fail(L"temporary_identity_open", target);
  }
  // All native reads are complete. Release the source's no-delete handle so an
  // existing target hard link to this very file can be unlinked by replacement.
  input.close();
  // A target is never opened for data writes. Replacement unlinks its old name,
  // so even an ordinary hard link to a source file cannot overwrite the source.
  return copy.Publish(output.get(), target, guards, read_only);
}

}  // namespace file_ops
