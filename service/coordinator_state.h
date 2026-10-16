#pragma once

#include <map>
#include <string>
#include <vector>

#include "../domain/model.h"
#include "../engine/job.h"

namespace backup {
namespace service {

constexpr size_t kMaximumSchedules = 1024;
constexpr size_t kMaximumPending = 1024;
constexpr size_t kMaximumJobs = 4096;

enum class JobStatus { accepted, succeeded, failed, cancelled, interrupted };

struct PendingTrigger {
  std::string schedule_id;
  uint64_t revision = 0;
  int64_t event_index = -1;  // -1 is an explicit run request.
  int64_t minute = 0;
  engine::EventContext context;
};

struct ScheduleState {
  domain::OwnedSchedule schedule;
  std::vector<int64_t> event_minutes;  // -1 means never accepted.
};

struct JobRecord {
  std::string job_id;
  domain::OwnedSchedule snapshot;
  PendingTrigger trigger;
  JobStatus status = JobStatus::accepted;
  bool cancel_requested = false;
  engine::JobResult result;
};

struct CoordinatorState {
  uint64_t sequence = 0;
  std::map<std::string, ScheduleState> schedules;
  std::vector<PendingTrigger> pending;
  std::map<std::string, JobRecord> jobs;
};

std::string Utf8(const std::wstring& text);
std::wstring Wide(const std::string& text);
std::string NewId();
bool ValidMinute(int64_t minute);
bool SaveState(const CoordinatorState& state, std::string* json);
bool LoadState(const std::string& json, CoordinatorState* state);
bool ApplyProgress(const JobRecord& job, ScheduleState* schedule);
bool SetActivation(ScheduleState* schedule, const PendingTrigger& trigger);

}  // namespace service
}  // namespace backup
