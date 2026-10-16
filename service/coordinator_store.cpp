#include "stdafx.h"

#include "coordinator_store.h"

#include <utility>

namespace backup {
namespace service {
namespace {
constexpr size_t kMaximumStateBytes = 16 * 1024 * 1024;

bool Regular(HANDLE file) {
  BY_HANDLE_FILE_INFORMATION info = {};
  return file != INVALID_HANDLE_VALUE && GetFileInformationByHandle(file, &info) && info.nNumberOfLinks == 1 &&
         !(info.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT));
}

HANDLE OpenControl(const std::wstring& path, DWORD share) {
  HANDLE file = CreateFileW(path.c_str(), GENERIC_READ | GENERIC_WRITE, share, nullptr, OPEN_ALWAYS, FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
  if (!Regular(file)) {
    const DWORD error = file == INVALID_HANDLE_VALUE ? GetLastError() : ERROR_INVALID_DATA;
    if (file != INVALID_HANDLE_VALUE)
      CloseHandle(file);
    SetLastError(error);
    return INVALID_HANDLE_VALUE;
  }
  return file;
}
}  // namespace

CoordinatorStore::CoordinatorStore(std::wstring directory, file_ops::Observer observer)
    : directory_(std::move(directory)), observer_(std::move(observer)) {
}

CoordinatorStore::~CoordinatorStore() {
  if (lease_ != INVALID_HANDLE_VALUE)
    CloseHandle(lease_);
  if (lock_ != INVALID_HANDLE_VALUE)
    CloseHandle(lock_);
}

bool CoordinatorStore::Open(CoordinatorState* state) {
  if (!state || ready_ || lock_ != INVALID_HANDLE_VALUE)
    return false;
  std::wstring canonical;
  if (!file_ops::OrdinaryPath(directory_.c_str(), &directory_) || !file_ops::ResolveGuarded(directory_, &guards_, &canonical) ||
      !file_ops::EnsureDirectory(directory_, &guards_))
    return false;
  lease_path_ = file_ops::Join(directory_, L"file-actions.lease");
  lock_ = OpenControl(file_ops::Join(directory_, L"coordinator.lock"), 0);
  if (lock_ == INVALID_HANDLE_VALUE)
    return false;
  // Worker lease guards pin directory_, so publication has its own child
  // directory. Only its parent guard needs relaxing during native rename.
  const auto state_directory = file_ops::Join(directory_, L"state");
  if (!file_ops::EnsureDirectory(state_directory, &guards_))
    return false;
  path_ = file_ops::Join(state_directory, L"coordinator.json");
  lease_ = OpenControl(lease_path_, FILE_SHARE_READ | FILE_SHARE_WRITE);
  if (lease_ == INVALID_HANDLE_VALUE)
    return false;
  file_ops::FileHandle input(
      CreateFileW(path_.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT, nullptr));
  if (input.get() == INVALID_HANDLE_VALUE) {
    if (GetLastError() != ERROR_FILE_NOT_FOUND)
      return false;
    *state = {};
    ready_ = true;
    return true;
  }
  LARGE_INTEGER size = {};
  if (!Regular(input.get()) || !GetFileSizeEx(input.get(), &size) || size.QuadPart <= 0 || size.QuadPart > kMaximumStateBytes)
    return false;
  std::string bytes(static_cast<size_t>(size.QuadPart), '\0');
  DWORD read = 0;
  if (!ReadFile(input.get(), &bytes[0], static_cast<DWORD>(bytes.size()), &read, nullptr) || read != bytes.size() ||
      !LoadState(bytes, state))
    return false;
  ready_ = true;
  return true;
}

CommitResult CoordinatorStore::Commit(const CoordinatorState& state) {
  file_ops::ResetFailureDiagnostic();
  file_ops::StagedFile staged;
  try {
    std::string bytes;
    CoordinatorState checked;
    if (!ready_ || !SaveState(state, &bytes) || bytes.size() > kMaximumStateBytes || !LoadState(bytes, &checked)) {
      file_ops::Fail(L"coordinator_state", path_, ERROR_INVALID_DATA);
      return {};
    }
    // Existing links/foreign identities must not be replaced even though rename
    // would leave their target bytes intact: the store has exactly one identity.
    const DWORD attributes = GetFileAttributesW(path_.c_str());
    if (attributes != INVALID_FILE_ATTRIBUTES) {
      file_ops::FileHandle existing(
          CreateFileW(path_.c_str(), FILE_READ_ATTRIBUTES, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT, nullptr));
      if (!Regular(existing.get()))
        return {};
    } else if (GetLastError() != ERROR_FILE_NOT_FOUND)
      return {};
    if (!staged.Create(path_, observer_))
      return {};
    HANDLE duplicate = INVALID_HANDLE_VALUE;
    if (!DuplicateHandle(GetCurrentProcess(), staged.get(), GetCurrentProcess(), &duplicate, 0, FALSE, DUPLICATE_SAME_ACCESS))
      return {};
    file_ops::FileHandle output(duplicate);
    size_t offset = 0;
    while (offset < bytes.size()) {
      DWORD written = 0;
      const DWORD remaining = static_cast<DWORD>(bytes.size() - offset);
      const BOOL written_ok = Write(output.get(), bytes.data() + offset, remaining, &written);
      if (!written_ok || !written || written > remaining) {
        file_ops::Fail(L"coordinator_write", path_, written_ok ? ERROR_WRITE_FAULT : GetLastError());
        return {};
      }
      offset += written;
    }
    const bool flushed = Flush(output.get()) != FALSE;
    const DWORD flush_error = GetLastError();
    const bool closed = Close(output.release()) != FALSE;
    if (!flushed || !closed) {
      file_ops::Fail(flushed ? L"coordinator_close" : L"coordinator_flush", path_, flushed ? GetLastError() : flush_error);
      return {};
    }
    if (observer_)
      observer_(file_ops::Checkpoint::temporary_copied, staged.path());
    const bool published = staged.Publish(path_, &guards_, FALSE, observer_);
    return {published, staged.published()};
  } catch (const std::exception&) {
    if (!file_ops::GetFailureDiagnostic().stage)
      file_ops::Fail(L"coordinator_exception", path_, ERROR_UNHANDLED_EXCEPTION);
    return {false, staged.published()};
  }
}

BOOL CoordinatorStore::Write(HANDLE file, const void* bytes, DWORD size, DWORD* written) {
  return WriteFile(file, bytes, size, written, nullptr);
}

BOOL CoordinatorStore::Flush(HANDLE file) {
  return FlushFileBuffers(file);
}

BOOL CoordinatorStore::Close(HANDLE file) noexcept {
  return CloseHandle(file);
}
}  // namespace service
}  // namespace backup
