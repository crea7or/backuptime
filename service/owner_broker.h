#pragma once

#include "ipc_pipe.h"

namespace backup {
namespace service {
enum class PeerRole { worker, session };

struct TaskFacts {
  std::string owner_sid;
  std::string display_name;  // Presentation only, from the validated principal.
  contracts::LogonMode logon = contracts::LogonMode::password;
  bool enabled = false, demand = false, least_privilege = false, protected_task = false, signed_in = false;
  bool parallel = false, conditions_clear = false, unlimited = false;
  size_t actions = 0, triggers = 0;
  std::wstring executable, arguments, directory;
};

std::string NewCapability();
bool IsCapability(const std::string& value);
bool ValidTask(const TaskFacts& facts, const std::string& owner, const std::wstring& worker);
bool EligibleTask(const TaskFacts& facts, const JobRecord* job);

struct PowerGrant {
  std::string owner_sid, schedule_id, action_id, digest;
  uint64_t revision = 0;
};

bool AllowsPower(const std::vector<PowerGrant>& grants, const JobRecord& job, size_t index);
std::string ActionDigest(const domain::Definition& action);

class TaskRun {
 public:

  virtual ~TaskRun() = default;
  virtual bool Finished() = 0;  // Positive proof of instance termination.
  virtual void Stop() = 0;      // Never means joined by itself.
};

class OwnerPlatform {
 public:

  virtual ~OwnerPlatform() = default;
  virtual bool Inspect(const std::string& owner, TaskFacts* facts) = 0;
  virtual std::unique_ptr<TaskRun> Launch(const std::string& owner, const std::string& ticket) = 0;
  virtual bool Quiesce(const std::string& owner) = 0;
  virtual bool Verify(const PipePeer& peer, PeerRole role, const std::string& owner) = 0;
  virtual bool Power(const domain::Definition& action) = 0;
};

class OwnerBroker : public WorkerHost {
 public:

  OwnerBroker(OwnerPlatform& platform,
              std::wstring worker,
              std::vector<PowerGrant> grants = {},
              std::function<uint64_t()> milliseconds = GetTickCount64);
  ~OwnerBroker();
  bool Ready(const std::string& owner) override;
  picojson::object OwnerStatus(const std::string& owner) const;
  picojson::object Progress(const std::string& job) const;
  std::unique_ptr<Worker> Prepare(const JobRecord& job, const std::wstring& lease) override;
  std::unique_ptr<Worker> Recover(const JobRecord& job, const std::wstring& lease) override;
  contracts::Response Handle(const PipePeer& peer, const std::string& bytes);

  void SetDrain(std::function<void()> drain) {
    drain_ = std::move(drain);
  }

  void SetPowerAdmission(std::function<bool(const std::string&, size_t)> admission) {
    power_admission_ = std::move(admission);
  }

 private:

  struct Control;
  struct Session;
  class OwnerWorker;
  void Check(Control& control);
  void Cancel(Control& control);
  engine::JobResult Join(Control& control);
  void Expire();
  contracts::Response WorkerRequest(const PipePeer& peer, const contracts::Request& request);
  contracts::Response SessionRequest(const PipePeer& peer, const contracts::Request& request);
  picojson::object External(Control& control, size_t index, uint64_t deadline);
  OwnerPlatform& platform_;
  std::wstring worker_;
  std::vector<PowerGrant> grants_;
  std::function<uint64_t()> milliseconds_;
  std::function<void()> drain_;
  std::function<bool(const std::string&, size_t)> power_admission_;
  std::map<std::string, picojson::object> statuses_;
  std::map<std::string, std::weak_ptr<Control>> tickets_;
  std::map<DWORD, std::unique_ptr<Session>> sessions_;
};
}  // namespace service
}  // namespace backup
