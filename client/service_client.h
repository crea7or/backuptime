#pragma once

#include <condition_variable>
#include <mutex>
#include <optional>
#include <thread>

#include "../service/ipc_pipe.h"

namespace backup {
namespace client {
using Exchange = std::function<bool(const contracts::Request&, contracts::Response*, const std::atomic_bool&, DWORD*)>;

struct Snapshot {
  bool connected = false;
  contracts::CallerIdentity caller;
  std::string epoch, owner_filter;
  std::vector<domain::OwnedSchedule> schedules;
  picojson::array jobs, logs;
  picojson::object owners;
};

// One transport thread owns this model. Failed refreshes publish no cached rows.
// Ambiguous mutations retain their exact envelope until an explicit Retry.
class Model {
 public:

  explicit Model(Exchange exchange);
  bool Refresh(const std::string& owner, const std::atomic_bool& cancelled);
  bool Mutate(contracts::Command command, picojson::object body, const std::atomic_bool& cancelled);
  bool Retry(const std::atomic_bool& cancelled);

  const Snapshot& snapshot() const {
    return snapshot_;
  }

  bool pending() const {
    return pending_.has_value();
  }

  uint64_t identity_generation() const {
    return generation_;
  }

  contracts::Status status() const {
    return status_;
  }

  DWORD error() const {
    return error_;
  }

 private:

  bool Call(const contracts::Request& request, contracts::Response* response, const std::atomic_bool& cancelled);
  bool Hello(const std::atomic_bool& cancelled, Snapshot* next);
  bool Page(contracts::Command command, Snapshot* next, picojson::array* rows, const std::atomic_bool& cancelled);
  bool SendPending(const std::atomic_bool& cancelled);
  void Offline();
  Exchange exchange_;
  Snapshot snapshot_;
  contracts::CallerIdentity identity_;
  uint64_t generation_ = 0;
  std::optional<contracts::Request> pending_;
  contracts::CallerIdentity pending_identity_;
  contracts::Status status_ = contracts::Status::unavailable;
  DWORD error_ = 0;
};

struct View {
  Snapshot snapshot;
  bool busy = false, pending = false;
  uint64_t serial = 0, identity_generation = 0, completion = 0;
  contracts::Status status = contracts::Status::unavailable;
  DWORD error = 0;
};

// No HWND, Core, registry, local scheduler or action executor crosses this boundary.
// Stop cancels transport I/O and joins only the client thread, never service jobs.
class Session {
 public:

  explicit Session(Exchange exchange);
  ~Session();
  bool Refresh(std::string owner = {});
  bool Submit(contracts::Command command, picojson::object body);
  bool Retry();
  View Read() const;
  View State() const;  // Connection/operation metadata only; no row copies.
  void Stop();

 private:

  enum class Work { refresh, mutation, retry };

  struct Operation {
    Work work;
    contracts::Command command;
    picojson::object body;
    std::string owner;
  };

  bool Queue(Operation operation);
  void Run();
  Model model_;
  mutable std::mutex mutex_;
  std::condition_variable wake_;
  std::optional<Operation> operation_;
  View view_;
  std::atomic_bool cancelled_{false};
  std::thread thread_;
};

Exchange NativeExchange();
}  // namespace client
}  // namespace backup
