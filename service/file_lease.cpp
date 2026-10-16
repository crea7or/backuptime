#include "stdafx.h"

#include "file_lease.h"

#include <chrono>
#include <thread>

namespace backup {
namespace service {
CrossProcessFileLease::~CrossProcessFileLease() {
  const DWORD error = GetLastError();
  if (locked_) {
    OVERLAPPED offset = {};
    UnlockFileEx(file_, 0, 1, 0, &offset);
  }
  if (file_ != INVALID_HANDLE_VALUE)
    CloseHandle(file_);
  SetLastError(error);
}

std::unique_ptr<CrossProcessFileLease> CrossProcessFileLease::Acquire(const std::wstring& path, const engine::Cancellation& cancellation) {
  auto lease = std::unique_ptr<CrossProcessFileLease>(new CrossProcessFileLease);
  std::wstring absolute, parent, canonical;
  if (cancellation.IsCancelled()) {
    file_ops::Fail(L"file_lease", path, ERROR_CANCELLED);
    return {};
  }
  if (!file_ops::OrdinaryPath(path.c_str(), &absolute) || !file_ops::Parent(absolute, &parent) ||
      !file_ops::ResolveGuarded(parent, &lease->guards_, &canonical)) {
    file_ops::Fail(L"file_lease_path", path, ERROR_INVALID_NAME);
    return {};
  }
  lease->file_ = CreateFileW(
      absolute.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
  if (lease->file_ == INVALID_HANDLE_VALUE) {
    file_ops::Fail(L"file_lease_open", path);
    return {};
  }
  BY_HANDLE_FILE_INFORMATION info = {};
  if (!GetFileInformationByHandle(lease->file_, &info) || info.nNumberOfLinks != 1 ||
      (info.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT))) {
    file_ops::Fail(L"file_lease_identity", path, ERROR_INVALID_DATA);
    return {};
  }
  for (;;) {
    if (cancellation.IsCancelled()) {
      file_ops::Fail(L"file_lease", path, ERROR_CANCELLED);
      return {};
    }
    OVERLAPPED offset = {};
    if (LockFileEx(lease->file_, LOCKFILE_EXCLUSIVE_LOCK | LOCKFILE_FAIL_IMMEDIATELY, 0, 1, 0, &offset)) {
      lease->locked_ = true;
      if (!cancellation.IsCancelled())
        return lease;
      file_ops::Fail(L"file_lease", path, ERROR_CANCELLED);
      return {};
    }
    if (GetLastError() != ERROR_LOCK_VIOLATION) {
      file_ops::Fail(L"file_lease_lock", path);
      return {};
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(25));
  }
}
}  // namespace service
}  // namespace backup
