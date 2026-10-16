#pragma once

#include "coordinator_store.h"
#include "migration.h"

namespace backup {
namespace service {
inline constexpr wchar_t kExecutionOwnerFile[] = L"execution-owner.lock";

// Caller must validate the protected machine root. Tests use disposable roots.
// Exclusive open, no following links, no retry or timeout-based lock stealing.
class ExecutionOwner {
 public:

  static std::unique_ptr<ExecutionOwner> Acquire(const std::wstring& root);

 private:

  ExecutionOwner() = default;
  ItemRoot guards_;
  std::unique_ptr<file_ops::FileHandle> file_;
};

contracts::CallerIdentity MigrationCaller();
std::wstring ServiceDataRoot();
std::string ReadMigrationFile(const std::wstring& path, size_t maximum = contracts::kMaximumDocument);
void WriteMigrationFile(const std::wstring& path, const std::string& bytes);
std::wstring PrivateMigrationDirectory(const std::wstring& parent, const std::string& id = NewId());
void PinMigrationDirectory(const std::wstring& path, ItemRoot* guards);

struct MigrationSource {
  std::wstring path;
  std::string owner_sid;
  bool confirmed = false;
};

struct MigrationResult {
  bool success = false, committed = false;
  std::wstring directory;
};

// Explicit elevated offline transaction; all inputs validated and snapshotted
// before one store commit. Reject accepted work or queued triggers. The stable
// deployment ID is retained across explicit retries; no implicit new batch.
MigrationResult StageLegacySources(const std::wstring& root,
                                   const std::vector<MigrationSource>& sources,
                                   const contracts::CallerIdentity& caller,
                                   const std::string& deployment_id,
                                   file_ops::Observer observer = {});
}  // namespace service
}  // namespace backup
