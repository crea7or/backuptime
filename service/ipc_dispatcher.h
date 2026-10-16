#pragma once

#include <functional>

#include "coordinator.h"

namespace backup {
namespace service {
std::string RequestDigest(const contracts::Request& request);

// Coordinator-thread dispatcher. Transport supplies an authenticated identity
// for every request; wire data and cursors never supply authority.
class IpcDispatcher {
 public:

  explicit IpcDispatcher(Coordinator& coordinator, std::function<uint64_t()> milliseconds = GetTickCount64);

  void SetOwnerStatus(std::function<picojson::object(const std::string&)> status) {
    owner_status_ = std::move(status);
  }

  void SetJobProgress(std::function<picojson::object(const std::string&)> progress) {
    job_progress_ = std::move(progress);
  }

  contracts::Response Handle(const contracts::CallerIdentity& caller, const std::string& bytes);

 private:

  struct Snapshot {
    contracts::CallerIdentity caller;
    contracts::Command command;
    std::string filter, text;
    std::vector<picojson::value> rows;
    uint64_t expires = 0;
    size_t bytes = 0;
    picojson::object owners;
  };

  struct Subscription {
    contracts::CallerIdentity caller;
    std::string filter;
    std::map<std::string, JournalOwner> positions;
    uint64_t expires = 0;
  };

  contracts::Response Read(const contracts::CallerIdentity& caller, const contracts::Request& request);
  contracts::Response Subscribe(const contracts::CallerIdentity& caller, const contracts::Request& request, const std::string& owner);
  void Expire();
  std::function<picojson::object(const std::string&)> owner_status_;
  std::function<picojson::object(const std::string&)> job_progress_;
  Coordinator& coordinator_;
  std::function<uint64_t()> milliseconds_;
  std::map<std::string, Snapshot> snapshots_;
  std::map<std::string, Subscription> subscriptions_;
};
}  // namespace service
}  // namespace backup
