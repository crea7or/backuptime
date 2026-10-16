#pragma once

#include "owner_broker.h"

namespace backup {
namespace service {
using OwnerExchange = std::function<bool(const contracts::Request&, contracts::Response*)>;
using ProcessExecutor = std::function<bool(const domain::Definition&, const engine::Cancellation&)>;

class OwnerRuntime : public engine::WindowsRuntime {
 public:

  OwnerRuntime(std::wstring archive, std::string ticket, OwnerExchange exchange, ProcessExecutor process = {});
  void Emit(const engine::Report& report) override;
  picojson::object Progress();
  bool ResolveFolder(const domain::Definition& folder, const engine::EventContext& event, std::wstring* path) override;
  bool ExternalAction(const domain::Definition& action, const engine::Cancellation& cancellation) override;

 private:

  std::string ticket_;
  OwnerExchange exchange_;
  ProcessExecutor process_;
  std::atomic<size_t> action_{0};
  std::mutex progress_mutex_;
  picojson::object progress_;
};

bool ExecuteOwnerProcess(const domain::Definition& action, const engine::Cancellation& cancellation);
// The calling process is already the execution owner. No impersonation/launch
// fallback is available. Runtime creation is injectable only for isolated tests.
int RunOwner(const std::string& ticket,
             const std::string& owner,
             OwnerExchange exchange,
             std::function<std::unique_ptr<engine::Runtime>()> runtime,
             std::function<DWORD()> prepare = {});
using SessionDisplay = std::function<bool(const domain::Definition&, DWORD, const std::atomic_bool&)>;
bool RunSessionAction(const picojson::object& request, OwnerExchange exchange, SessionDisplay display);
bool DisplaySessionAction(const domain::Definition& action, DWORD timeout, const std::atomic_bool& cancelled);
}  // namespace service
}  // namespace backup
