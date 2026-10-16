#pragma once

#include <thread>

#include "coordinator_events.h"
#include "coordinator_store.h"
#include "migration.h"

namespace backup {
namespace service {

class Worker {
 public:

  virtual ~Worker() = default;
  virtual bool Start() = 0;
  virtual bool Finished() const = 0;
  virtual void Cancel() = 0;
  // Idempotent. Return only after actual worker/process termination, including
  // on cancel. Persistence failure can require collecting this result again.
  virtual engine::JobResult Join() = 0;
};

class WorkerHost {
 public:

  virtual ~WorkerHost() = default;
  virtual bool Ready(const std::string& owner_sid) = 0;
  // Prepare cannot execute anything. Start is called only after durable intent.
  virtual std::unique_ptr<Worker> Prepare(const JobRecord& job, const std::wstring& lease_path) = 0;
  // Reattach an old worker without launching/replaying it. Null means positively
  // verified absent/terminated, not an unavailable owner or failed lookup. Throw
  // when identity/lifetime cannot be established; startup then fails closed.
  virtual std::unique_ptr<Worker> Recover(const JobRecord& job, const std::wstring& lease_path) = 0;
};

// Explicit owner-runtime adapter for tests/verified owner workers. The future
// broker host must launch authenticated owner processes; it must not use this
// helper to execute arbitrary user actions under the broker's own identity.
std::unique_ptr<Worker> MakeEngineWorker(const JobRecord& job, const std::wstring& lease_path, std::unique_ptr<engine::Runtime> runtime);

enum class CoordinatorResult { ok, invalid, not_found, conflict, busy, unavailable };

struct Mutation {
  RequestKey key;
  contracts::Command command = contracts::Command::hello;
  std::string id, owner_sid;
  uint64_t expected_revision = 0;
  domain::Definition definition;
  std::vector<std::string> action_ids;
  LegacyConfiguration legacy;
  std::string source_sha256;
  bool owner_confirmed = false;
};

struct MutationReply {
  contracts::Status status = contracts::Status::unavailable;
  picojson::object body;
};

struct JournalView {
  std::map<std::string, JournalOwner> owners;
  std::vector<ChangeRecord> changes;
};

// All methods except DeviceProvider::Post run on one event-loop thread. Callback
// reentry is rejected; no coordinator lock is held across host/worker callbacks.
class Coordinator {
 public:

  Coordinator(
      CoordinatorStore& store, WorkerHost& host, Clock& clock, DeviceProvider& devices, std::function<std::string()> id_source = NewId);
  ~Coordinator();
  bool Start();
  bool Stop();
  CoordinatorResult Put(const contracts::CallerIdentity& caller, const domain::OwnedSchedule& schedule, uint64_t expected_revision);
  CoordinatorResult Remove(const contracts::CallerIdentity& caller, const std::string& id, uint64_t expected_revision);
  CoordinatorResult Run(const contracts::CallerIdentity& caller, const std::string& id);
  CoordinatorResult Cancel(const contracts::CallerIdentity& caller, const std::string& job_id);
  std::vector<domain::OwnedSchedule> Schedules(const contracts::CallerIdentity& caller) const;
  std::vector<JobRecord> Jobs(const contracts::CallerIdentity& caller) const;
  bool Pump();
  MutationReply ExecuteMutation(const contracts::CallerIdentity& caller, const Mutation& mutation);
  bool AdmitPower(const std::string& job_id, size_t action_index);
  std::string RequestEpoch() const;
  JournalView Journal(const contracts::CallerIdentity& caller) const;

  bool running() const {
    return running_ && !faulted_;
  }

  size_t ActiveWorkers() const {
    return workers_.size();
  }

 private:

  class Call;
  bool OnThread() const;
  bool Commit(CoordinatorState candidate);
  bool Capture();
  bool Dispatch();
  bool Collect(bool stopping);
  CoordinatorStore& store_;
  WorkerHost& host_;
  Clock& clock_;
  DeviceProvider& devices_;
  std::function<std::string()> id_source_;
  std::thread::id thread_;
  CoordinatorState state_;
  std::map<std::string, std::unique_ptr<Worker>> workers_;
  bool running_ = false, faulted_ = false, busy_ = false;
  MutationReceipt* pending_receipt_ = nullptr;
};

}  // namespace service
}  // namespace backup
