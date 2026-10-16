#pragma once

#include <atomic>
#include <memory>

#include "ipc_dispatcher.h"

namespace backup {
namespace service {
struct PipeOptions {
  std::wstring name;
  std::string broker_sid, client_sid;
  size_t connections = 4, queued_requests = 16;
  DWORD timeout_ms = 5000;
  bool pin_peers = false;
};

struct PipePeer {
  contracts::CallerIdentity caller;
  DWORD process_id = 0, session_id = 0;
  std::shared_ptr<void> process;
};

// Start/Stop/Poll belong to the coordinator thread. Pipe workers only move
// authenticated envelopes; they never call the coordinator or hold its locks.
class PipeServer {
 public:

  PipeServer();
  ~PipeServer();
  PipeServer(const PipeServer&) = delete;
  PipeServer& operator=(const PipeServer&) = delete;
  bool Start(const PipeOptions& options, DWORD* error);
  size_t Poll(IpcDispatcher& dispatcher, size_t maximum = 4);
  using Handler = std::function<contracts::Response(const PipePeer&, const std::string&)>;
  size_t Poll(const Handler& handler, size_t maximum = 4);
  size_t Queued() const;
  void Stop();

 private:

  struct Impl;
  std::unique_ptr<Impl> impl_;
};

// Exactly one trust source is required. Production clients use the configured
// SCM service name. A trusted process HANDLE is for an already verified host,
// never a PID obtained from an untrusted pipe or command argument.
struct ServerTrust {
  std::wstring service_name;
  HANDLE process = nullptr;
  bool allow_stopping = false;
};

bool IsServingState(DWORD state, bool allow_stopping);

class PipeClient {
 public:

  explicit PipeClient(const ServerTrust& trust);
  ~PipeClient();
  PipeClient(const PipeClient&) = delete;
  PipeClient& operator=(const PipeClient&) = delete;
  // A fresh connection is authenticated before sending any bytes. Errors can
  // mean the command committed: retry the identical request ID/body/epoch.
  bool Call(const std::wstring& name,
            const contracts::Request& request,
            contracts::Response* response,
            DWORD timeout_ms,
            const std::atomic_bool* cancelled,
            DWORD* error);

 private:

  std::wstring service_name_;
  HANDLE process_ = nullptr;
  bool allow_stopping_ = false;
};
}  // namespace service
}  // namespace backup
