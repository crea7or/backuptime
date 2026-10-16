#pragma once

#include <functional>
#include <memory>
#include <utility>

#include "../domain/model.h"
#include "file_actions.h"

namespace backup {
namespace engine {
struct EventContext {
  std::wstring device_path;
};

class FileLease {
 public:

  virtual ~FileLease() = default;
};

class Runtime {
 public:

  virtual ~Runtime() = default;
  virtual void Emit(const Report& report) = 0;
  virtual FILETIME Now() = 0;
  virtual bool ResolveFolder(const domain::Definition& folder, const EventContext& event, std::wstring* path) = 0;
  virtual bool ArchiveName(const domain::Definition& action, std::wstring* name) = 0;
  virtual bool WriteArchive(CE7Zip* archive, LPCWSTR path) = 0;
  virtual bool Wait(DWORD milliseconds, const Cancellation& cancellation) = 0;
  virtual bool ExternalAction(const domain::Definition& action, const Cancellation& cancellation) = 0;

  // Standalone/legacy hosts use the existing process-local lease. Coordinated
  // owner workers override this to acquire the same cross-process native lease.
  virtual std::unique_ptr<FileLease> AcquireFileLease(const Cancellation&) {
    return std::make_unique<FileLease>();
  }

  virtual void Checkpoint(size_t, file_ops::Checkpoint, const std::wstring&) {
  }
};

// Windows filesystem/profile/time adapter. The host still supplies reporting and
// process/power/session policy; those effects have no implicit privileged default.
// Run this adapter only in the verified execution owner's process (phase 6).
class WindowsRuntime : public Runtime {
 public:

  explicit WindowsRuntime(std::wstring archive_library) : archive_library_(std::move(archive_library)) {
  }

  FILETIME Now() override;
  bool ResolveFolder(const domain::Definition& folder, const EventContext& event, std::wstring* path) override;
  bool ArchiveName(const domain::Definition& action, std::wstring* name) override;
  bool WriteArchive(CE7Zip* archive, LPCWSTR path) override;
  bool Wait(DWORD milliseconds, const Cancellation& cancellation) override;

 private:

  std::wstring archive_library_;
};

std::wstring Text(const picojson::object& fields, const char* key);
bool FormatArchiveName(const std::wstring& pattern, std::wstring* name);

class ResolvedFolder : public FolderSource, public SelectionFilter {
 public:

  ResolvedFolder(const domain::Definition& definition, std::wstring path);

  LPCWSTR Path() override {
    return path_.c_str();
  }

  BOOL ContentOnly() override {
    return content_;
  }

  BOOL Recursive() override {
    return recursive_;
  }

  SelectionFilter* Filter() override {
    return this;
  }

  BOOL Accept(WIN32_FIND_DATA* data) override;

  bool FilterFolders() override {
    return (flags_ & 1) != 0;
  }

 private:

  std::wstring path_;
  std::vector<std::wstring> masks_;
  DWORD flags_;
  BOOL content_, recursive_, exclude_;
};
}  // namespace engine
}  // namespace backup
