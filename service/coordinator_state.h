#pragma once

#include <map>
#include <string>
#include <vector>

#include "../contracts/ipc.h"
#include "../domain/model.h"
#include "../engine/job.h"

namespace backup {
namespace service {

constexpr size_t kMaximumSchedules = 1024;
constexpr size_t kMaximumPending = 1024;
constexpr size_t kMaximumJobs = 4096;
constexpr size_t kMaximumReceipts = 1024;
constexpr size_t kMaximumChanges = 1024;
constexpr size_t kMaximumJournalOwners = 1024;
std::string NewId();

struct RequestKey {
  std::string request_id, epoch, digest;
};

struct MutationReceipt {
  RequestKey key;
  std::string actor_sid, owner_sid, subject_id;
  bool administrator = false;
  contracts::Command command = contracts::Command::hello;
  contracts::Status status = contracts::Status::ok;
  picojson::object reply;
};

struct JournalOwner {
  std::string epoch;
  uint64_t sequence = 0;
};

struct ChangeRecord {
  std::string id, owner_sid, actor_sid, subject_id, kind;
  uint64_t sequence = 0, revision = 0;
  DWORD error = 0;
  int64_t minute = -1;
};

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
  std::vector<std::string> power_intents;
};

struct CoordinatorState {
  uint64_t sequence = 0;
  std::map<std::string, ScheduleState> schedules;
  std::vector<PendingTrigger> pending;
  std::map<std::string, JobRecord> jobs;
  std::string request_epoch = NewId();
  std::vector<MutationReceipt> receipts;
  std::map<std::string, JournalOwner> journal_owners;
  std::vector<ChangeRecord> changes;
};

std::string Utf8(const std::wstring& text);
std::wstring Wide(const std::string& text);
bool ValidMinute(int64_t minute);
bool SaveState(const CoordinatorState& state, std::string* json);
bool LoadState(const std::string& json, CoordinatorState* state);
picojson::value EncodeJob(const JobRecord& job);
bool DecodeJob(const picojson::value& value, JobRecord* job);
bool ApplyProgress(const JobRecord& job, ScheduleState* schedule);
bool SetActivation(ScheduleState* schedule, const PendingTrigger& trigger);
void AppendChanges(CoordinatorState* candidate, const CoordinatorState& previous, const MutationReceipt* receipt, int64_t minute);
picojson::value SaveIpcState(const CoordinatorState& state);
bool LoadIpcState(const picojson::value& value, CoordinatorState* state);
picojson::value ChangeValue(const ChangeRecord& record);

}  // namespace service
}  // namespace backup
