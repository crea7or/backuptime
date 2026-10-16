#pragma once

#include <Windows.h>

#include <cstdint>
#include <string>

namespace backup {
namespace engine {

class Cancellation {
 public:

  virtual ~Cancellation() = default;
  virtual bool IsCancelled() const = 0;
};

class SelectionFilter {
 public:

  virtual ~SelectionFilter() = default;
  virtual BOOL Accept(WIN32_FIND_DATA* data) = 0;
  virtual bool FilterFolders() = 0;
};

class FolderSource {
 public:

  virtual ~FolderSource() = default;
  virtual LPCWSTR Path() = 0;
  virtual BOOL ContentOnly() = 0;
  virtual BOOL Recursive() = 0;
  virtual SelectionFilter* Filter() = 0;
};

struct TransferOptions {
  BOOL only_changed = FALSE;
  BOOL full_backup = TRUE;
  BOOL verify_contents = FALSE;
  BOOL allow_decrypted = FALSE;
  BOOL delete_extra = TRUE;
  BOOL replace_read_only = FALSE;
  FILETIME last_backup = {};
};

// Native actions report values; presentation and interactive effects are owned
// by the host. The native implementation never opens a modal error dialog.
enum class EventCode {
  copied,
  archived,
  copy_summary,
  archive_summary,
  delete_summary,
  failed,
  job_started,
  action_started,
  action_finished,
  action_duration,
  job_duration,
  chain_stopped,
  cancelled,
  job_finished,
  worker_failed
};

struct TransferStatistics {
  uint64_t copied = 0, failed = 0, bytes = 0;
};

struct Report {
  EventCode code = EventCode::failed;
  std::wstring source;
  std::wstring target;
  std::wstring stage;
  DWORD error = ERROR_SUCCESS;
  size_t action_index = 0;
  bool success = false;
  DWORD elapsed = 0;
  DWORD path_attributes = INVALID_FILE_ATTRIBUTES;
  TransferStatistics statistics;
  uint64_t output_bytes = 0;
};

}  // namespace engine
}  // namespace backup
