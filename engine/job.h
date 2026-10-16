#pragma once

#include <atomic>
#include <mutex>
#include <thread>

#include "../advanced_filter.h"
#include "runtime.h"

namespace backup {
namespace engine {
struct ActionResult {
  bool success = false;
  DWORD error = ERROR_SUCCESS;
  DWORD path_attributes = INVALID_FILE_ATTRIBUTES;
  std::wstring stage, path;
};

struct JobResult {
  bool success = false;
  bool cancelled = false;
  bool reporting_failed = false;
  DWORD error = ERROR_SUCCESS;
  std::vector<ActionResult> actions;
  std::vector<picojson::object> progress;
};

// Owns configuration and progress snapshots. The host runtime must outlive this
// job. Destruction cancels and joins; external backends must cooperate with the
// supplied cancellation token and bounded session deadlines (phase 6).
class Job : public Cancellation {
 public:

  Job(const domain::Definition& schedule,
      Runtime& runtime,
      EventContext event = {},
      const std::vector<std::shared_ptr<AdvancedFilter>>& progress_targets = {});
  ~Job() override;
  Job(const Job&) = delete;
  Job& operator=(const Job&) = delete;
  bool Start();

  static constexpr size_t WorkerLimit() {
    return 4;
  }

  void RequestCancel() {
    cancelled_.store(true);
  }

  bool IsCancelled() const override {
    return cancelled_.load();
  }

  bool Finished() const {
    return finished_.load();
  }

  JobResult Join();

 private:

  void Execute() noexcept;
  void JoinWorker();
  bool Emit(const Report& report) noexcept;
  domain::Definition schedule_;
  Runtime& runtime_;
  EventContext event_;
  std::vector<std::unique_ptr<AdvancedFilter>> progress_;
  std::atomic<bool> cancelled_{false}, finished_{false};
  std::mutex lifecycle_;
  std::mutex joining_;
  std::thread worker_;
  std::thread::id worker_id_;
  bool started_ = false;
  JobResult result_;
};

// Shared file action dispatch also serves headless fixtures. Progress is updated
// only after successful execution, never after cancellation or an exception.
bool ExecuteFile(const domain::Definition& action,
                 Runtime& runtime,
                 const Cancellation* cancellation,
                 const EventContext& event,
                 AdvancedFilter* progress,
                 size_t action_index = 0,
                 ScanStatistics* statistics = nullptr,
                 bool* reporting_failed = nullptr);
}  // namespace engine
}  // namespace backup
