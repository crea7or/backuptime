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
};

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
};
}  // namespace service
}  // namespace backup
