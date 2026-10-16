#pragma once

#include <set>

#include "owner_broker.h"

namespace backup {
namespace service {
inline constexpr wchar_t kServiceName[] = L"BackUpTime";
inline constexpr wchar_t kOwnerPipe[] = L"\\\\.\\pipe\\BackUpTime.Owner";
inline constexpr wchar_t kPublicPipe[] = L"\\\\.\\pipe\\BackUpTime";

struct HostConfig {
  std::wstring root, directory, worker, session;
  std::string broker_sid, service_sid;
  std::map<std::string, std::wstring> tasks;
  std::vector<PowerGrant> power_grants;
};

bool TrustedDescriptor(PSECURITY_DESCRIPTOR descriptor, bool directory, const std::set<std::string>& writers);

class ProtectedPaths {
 public:

  bool Pin(const std::wstring& path, bool directory, const std::set<std::string>& writers);

 private:

  std::vector<std::shared_ptr<void>> handles_;
};

std::string AccountSid(const std::wstring& account);
bool ParseHostConfig(const std::string& bytes, HostConfig* config);
bool ReadHostConfig(HostConfig* config, ProtectedPaths* pins);
bool VerifyBroker(const HostConfig& config);
bool GrantBrokerQuery();
bool GrantClientQuery();
bool ValidateControlPaths(const HostConfig& config);
bool GrantLeaseOwners(const HostConfig& config, const std::wstring& path);
bool OwnerProfileReady(const std::string& owner);
bool ActiveSession(const std::string& owner, DWORD session);

class WindowsOwnerPlatform : public OwnerPlatform {
 public:

  explicit WindowsOwnerPlatform(HostConfig config);
  ~WindowsOwnerPlatform();
  bool Inspect(const std::string& owner, TaskFacts* facts) override;
  std::unique_ptr<TaskRun> Launch(const std::string& owner, const std::string& ticket) override;
  bool Quiesce(const std::string& owner) override;
  bool Verify(const PipePeer& peer, PeerRole role, const std::string& owner) override;
  bool Power(const domain::Definition& action) override;

 private:

  struct Impl;
  std::unique_ptr<Impl> impl_;
};
}  // namespace service
}  // namespace backup
