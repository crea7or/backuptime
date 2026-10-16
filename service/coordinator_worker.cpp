#include "stdafx.h"

#include "coordinator.h"
#include "file_lease.h"

namespace backup {
namespace service {
namespace {
class LeasedRuntime : public engine::Runtime {
 public:

  LeasedRuntime(std::unique_ptr<engine::Runtime> runtime, std::wstring path) : runtime_(std::move(runtime)), path_(std::move(path)) {
  }

  void Emit(const engine::Report& report) override {
    runtime_->Emit(report);
  }

  FILETIME Now() override {
    return runtime_->Now();
  }

  bool ResolveFolder(const domain::Definition& folder, const engine::EventContext& event, std::wstring* path) override {
    return runtime_->ResolveFolder(folder, event, path);
  }

  bool ArchiveName(const domain::Definition& action, std::wstring* name) override {
    return runtime_->ArchiveName(action, name);
  }

  bool WriteArchive(CE7Zip* archive, LPCWSTR path) override {
    return runtime_->WriteArchive(archive, path);
  }

  bool Wait(DWORD milliseconds, const engine::Cancellation& token) override {
    return runtime_->Wait(milliseconds, token);
  }

  bool ExternalAction(const domain::Definition& action, const engine::Cancellation& token) override {
    return runtime_->ExternalAction(action, token);
  }

  void Checkpoint(size_t index, file_ops::Checkpoint point, const std::wstring& path) override {
    runtime_->Checkpoint(index, point, path);
  }

  std::unique_ptr<engine::FileLease> AcquireFileLease(const engine::Cancellation& cancellation) override {
    return CrossProcessFileLease::Acquire(path_, cancellation);
  }

 private:

  std::unique_ptr<engine::Runtime> runtime_;
  std::wstring path_;
};

class EngineWorker : public Worker {
 public:

  EngineWorker(const JobRecord& record, const std::wstring& path, std::unique_ptr<engine::Runtime> runtime)
      : runtime_(std::move(runtime), path), job_(record.snapshot.definition(), runtime_, record.trigger.context) {
  }

  bool Start() override {
    return job_.Start();
  }

  bool Finished() const override {
    return job_.Finished();
  }

  void Cancel() override {
    job_.RequestCancel();
  }

  engine::JobResult Join() override {
    return job_.Join();
  }

 private:

  LeasedRuntime runtime_;
  engine::Job job_;
};
}  // namespace

std::unique_ptr<Worker> MakeEngineWorker(const JobRecord& job, const std::wstring& path, std::unique_ptr<engine::Runtime> runtime) {
  if (!runtime || path.empty())
    return {};
  return std::make_unique<EngineWorker>(job, path, std::move(runtime));
}
}  // namespace service
}  // namespace backup
