#pragma once

#include "../file_operations.h"
#include "interfaces.h"

namespace backup {
namespace engine {
class Transfer {
 public:

  virtual ~Transfer() = default;
  virtual TransferOptions Options() = 0;
  virtual void CountFileCopied() = 0;
  virtual void CountFileNotCopied() = 0;
  virtual void AddCopiedSize(DWORD64 bytes) = 0;

  virtual TransferStatistics Statistics() const {
    return {};
  }

  virtual void OnFileCheckpoint(file_ops::Checkpoint, const std::wstring&) {
  }

  virtual void ReportEvent(const Report&) {
  }

  void ReportFailure(const std::wstring& source, const std::wstring& target = L"") {
    const DWORD error = GetLastError();
    const auto diagnostic = file_ops::GetFailureDiagnostic();
    Report report{EventCode::failed, source, target};
    if (report.source.empty())
      report.source = diagnostic.path;
    report.stage = diagnostic.stage ? diagnostic.stage : L"native_operation";
    report.error = diagnostic.error ? diagnostic.error : (error ? error : ERROR_GEN_FAILURE);
    report.path_attributes = diagnostic.stage ? diagnostic.path_attributes : INVALID_FILE_ATTRIBUTES;
    ReportEvent(report);
    SetLastError(error);
  }
};

struct ScanStatistics {
  size_t record_bytes = 0;
  size_t retained_records = 0;
  size_t verified_records = 0;
  size_t metadata_reads = 0;
};

bool Synchronize(Transfer* action,
                 FolderSource* settings,
                 const std::wstring& source,
                 const std::wstring& target,
                 const file_ops::Observer& observe,
                 ScanStatistics* statistics);
}  // namespace engine
}  // namespace backup
