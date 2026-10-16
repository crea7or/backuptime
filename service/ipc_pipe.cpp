#include "stdafx.h"

#include "ipc_pipe.h"

#include <algorithm>
#include <chrono>
#include <condition_variable>
#include <deque>
#include <mutex>
#include <thread>

#include "windows_identity.h"

namespace backup {
namespace service {
namespace {
class Handle {
 public:

  explicit Handle(HANDLE value = nullptr) : value_(value) {
  }

  ~Handle() {
    if (value_ && value_ != INVALID_HANDLE_VALUE)
      CloseHandle(value_);
  }

  Handle(const Handle&) = delete;
  Handle& operator=(const Handle&) = delete;

  HANDLE get() const {
    return value_;
  }

 private:

  HANDLE value_;
};

bool Fail(DWORD value, DWORD* error) {
  if (error)
    *error = value;
  return false;
}

bool ValidName(const std::wstring& name) {
  const std::wstring prefix = L"\\\\.\\pipe\\";
  if (name.size() <= prefix.size() || name.size() > 200 || name.compare(0, prefix.size(), prefix))
    return false;
  return std::all_of(name.begin() + prefix.size(), name.end(), [](wchar_t c) {
    return (c >= L'a' && c <= L'z') || (c >= L'A' && c <= L'Z') || (c >= L'0' && c <= L'9') || c == L'-' || c == L'_' || c == L'.';
  });
}

bool Aborted(const std::atomic_bool* cancelled, uint64_t deadline, DWORD* error) {
  if (cancelled && cancelled->load())
    return !Fail(ERROR_OPERATION_ABORTED, error);
  if (GetTickCount64() >= deadline)
    return !Fail(ERROR_TIMEOUT, error);
  return false;
}

bool Complete(HANDLE pipe, OVERLAPPED* operation, const std::atomic_bool* cancelled, uint64_t deadline, DWORD* transferred, DWORD* error) {
  while (!Aborted(cancelled, deadline, error)) {
    const DWORD wait = WaitForSingleObject(operation->hEvent, 25);
    if (wait == WAIT_OBJECT_0) {
      if (!GetOverlappedResult(pipe, operation, transferred, FALSE))
        return Fail(GetLastError(), error);
      return true;
    }
    if (wait != WAIT_TIMEOUT) {
      if (error)
        *error = GetLastError();
      break;
    }
  }
  const DWORD saved = error ? *error : ERROR_OPERATION_ABORTED;
  CancelIoEx(pipe, operation);
  // OVERLAPPED, its event and its buffer remain alive until cancellation has
  // completed, even if cancellation races a normal completion.
  DWORD ignored = 0;
  GetOverlappedResult(pipe, operation, &ignored, TRUE);
  return Fail(saved, error);
}

bool Transfer(HANDLE pipe, void* buffer, size_t size, bool write, const std::atomic_bool* cancelled, uint64_t deadline, DWORD* error) {
  Handle event(CreateEventW(nullptr, TRUE, FALSE, nullptr));
  if (!event.get())
    return Fail(GetLastError(), error);
  auto* bytes = static_cast<BYTE*>(buffer);
  while (size) {
    if (Aborted(cancelled, deadline, error))
      return false;
    OVERLAPPED operation = {};
    operation.hEvent = event.get();
    ResetEvent(event.get());
    DWORD transferred = 0;
    const DWORD part = static_cast<DWORD>(std::min<size_t>(size, 65536));
    const BOOL done =
        write ? WriteFile(pipe, bytes, part, &transferred, &operation) : ReadFile(pipe, bytes, part, &transferred, &operation);
    if (!done) {
      const DWORD native_error = GetLastError();
      if (native_error != ERROR_IO_PENDING)
        return Fail(native_error, error);
      if (!Complete(pipe, &operation, cancelled, deadline, &transferred, error))
        return false;
    }
    if (!transferred || transferred > part)
      return Fail(ERROR_BROKEN_PIPE, error);
    bytes += transferred;
    size -= transferred;
  }
  return true;
}

bool ReadFrame(HANDLE pipe, std::string* payload, const std::atomic_bool* cancelled, uint64_t deadline, DWORD* error) {
  BYTE header[4] = {};
  size_t length = 0;
  if (!Transfer(pipe, header, sizeof(header), false, cancelled, deadline, error))
    return false;
  if (!contracts::FrameLength(header, &length))
    return Fail(ERROR_INVALID_DATA, error);
  payload->resize(length);
  return Transfer(pipe, payload->data(), length, false, cancelled, deadline, error);
}

bool WriteFrame(HANDLE pipe, const std::string& payload, const std::atomic_bool* cancelled, uint64_t deadline, DWORD* error) {
  auto frame = contracts::Frame(payload);
  if (frame.empty())
    return Fail(ERROR_INVALID_DATA, error);
  return Transfer(pipe, frame.data(), frame.size(), true, cancelled, deadline, error);
}

bool Connect(HANDLE pipe, const std::atomic_bool& stopped) {
  Handle event(CreateEventW(nullptr, TRUE, FALSE, nullptr));
  if (!event.get())
    return false;
  OVERLAPPED operation = {};
  operation.hEvent = event.get();
  if (stopped.load())
    return false;
  if (ConnectNamedPipe(pipe, &operation))
    return true;
  const DWORD error = GetLastError();
  if (error == ERROR_PIPE_CONNECTED)
    return true;
  if (error != ERROR_IO_PENDING)
    return false;
  DWORD transferred = 0, ignored = 0;
  return Complete(pipe, &operation, &stopped, UINT64_MAX, &transferred, &ignored);
}

bool ServicePid(const std::wstring& name, DWORD* pid, bool allow_stopping) {
  SC_HANDLE manager = OpenSCManagerW(nullptr, nullptr, SC_MANAGER_CONNECT);
  if (!manager)
    return false;
  SC_HANDLE service = OpenServiceW(manager, name.c_str(), SERVICE_QUERY_STATUS);
  if (!service) {
    const DWORD error = GetLastError();
    CloseServiceHandle(manager);
    SetLastError(error);
    return false;
  }
  SERVICE_STATUS_PROCESS status = {};
  DWORD size = 0;
  const BOOL queried = QueryServiceStatusEx(service, SC_STATUS_PROCESS_INFO, reinterpret_cast<BYTE*>(&status), sizeof(status), &size);
  const DWORD error = queried ? ERROR_SERVICE_NOT_ACTIVE : GetLastError();
  CloseServiceHandle(service);
  CloseServiceHandle(manager);
  if (!queried || !IsServingState(status.dwCurrentState, allow_stopping) || !status.dwProcessId) {
    SetLastError(error);
    return false;
  }
  *pid = status.dwProcessId;
  return true;
}

bool VerifyServer(HANDLE pipe, HANDLE process, const std::wstring& service, bool allow_stopping, DWORD* error) {
  ULONG actual = 0;
  if (!GetNamedPipeServerProcessId(pipe, &actual))
    return Fail(GetLastError(), error);
  DWORD expected = 0;
  if (!service.empty()) {
    if (!ServicePid(service, &expected, allow_stopping))
      return Fail(GetLastError(), error);
  } else if (process)
    expected = GetProcessId(process);
  if (!expected || expected != actual)
    return Fail(ERROR_ACCESS_DENIED, error);
  Handle pin(process ? nullptr : OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION | SYNCHRONIZE, FALSE, actual));
  const HANDLE trusted = process ? process : pin.get();
  if (!trusted)
    return Fail(GetLastError(), error);
  if (WaitForSingleObject(trusted, 0) != WAIT_TIMEOUT || GetProcessId(trusted) != actual)
    return Fail(ERROR_ACCESS_DENIED, error);
  ULONG again = 0;
  if (!GetNamedPipeServerProcessId(pipe, &again) || again != actual)
    return Fail(ERROR_ACCESS_DENIED, error);
  if (!service.empty()) {
    DWORD current = 0;
    if (!ServicePid(service, &current, allow_stopping) || current != actual)
      return Fail(ERROR_ACCESS_DENIED, error);
  }
  return true;
}
}  // namespace

bool IsServingState(DWORD state, bool allow_stopping) {
  return state == SERVICE_RUNNING || (allow_stopping && state == SERVICE_STOP_PENDING);
}

struct PipeServer::Impl {
  struct Pending {
    PipePeer peer;
    std::string payload, reply;
    uint64_t deadline = 0;
    std::mutex mutex;
    std::condition_variable changed;
    bool abandoned = false, ready = false;
  };

  PipeOptions options;
  std::atomic_bool stopped{true};
  mutable std::mutex queue_mutex;
  std::deque<std::shared_ptr<Pending>> queue;
  std::vector<HANDLE> pipes;
  std::vector<std::thread> threads;

  void Serve(HANDLE pipe) {
    while (!stopped.load()) {
      if (!Connect(pipe, stopped)) {
        if (stopped.load())
          break;
        DisconnectNamedPipe(pipe);
        continue;
      }
      while (!stopped.load()) {
        auto request = std::make_shared<Pending>();
        request->deadline = GetTickCount64() + options.timeout_ms;
        DWORD error = 0;
        if (!ReadFrame(pipe, &request->payload, &stopped, request->deadline, &error) ||
            !ReadPipeIdentity(pipe, &request->peer.caller, &error))
          break;
        if (options.pin_peers) {
          ULONG pid = 0;
          if (!GetNamedPipeClientProcessId(pipe, &pid) || !pid)
            break;
          request->peer.process.reset(OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION | SYNCHRONIZE, FALSE, pid), CloseHandle);
          if (!request->peer.process || WaitForSingleObject(request->peer.process.get(), 0) != WAIT_TIMEOUT)
            break;
          ULONG confirmed = 0;
          if (!GetNamedPipeClientProcessId(pipe, &confirmed) || confirmed != pid || !ProcessIdToSessionId(pid, &request->peer.session_id))
            break;
          request->peer.process_id = pid;
        }
        bool queued = false;
        {
          std::lock_guard<std::mutex> lock(queue_mutex);
          if (queue.size() < options.queued_requests && !stopped.load()) {
            queue.push_back(request);
            queued = true;
          }
        }
        if (!queued) {
          contracts::Request parsed;
          contracts::ParseRequest(request->payload, &parsed);
          contracts::Response response{parsed.request_id, contracts::Status::busy, {}};
          if (!WriteFrame(pipe, contracts::Serialize(response), &stopped, request->deadline, &error))
            break;
          continue;
        }
        {
          std::unique_lock<std::mutex> lock(request->mutex);
          while (!request->ready && !stopped.load() && GetTickCount64() < request->deadline) {
            request->changed.wait_for(lock, std::chrono::milliseconds(25));
            DWORD available = 0;
            if (!request->ready && !PeekNamedPipe(pipe, nullptr, 0, nullptr, &available, nullptr)) {
              request->abandoned = true;
              break;
            }
          }
          if (!request->ready || request->abandoned || stopped.load()) {
            request->abandoned = true;
            break;
          }
        }
        if (!WriteFrame(pipe, request->reply, &stopped, request->deadline, &error))
          break;
      }
      DisconnectNamedPipe(pipe);
    }
  }
};

PipeServer::PipeServer() : impl_(std::make_unique<Impl>()) {
}

PipeServer::~PipeServer() {
  Stop();
}

bool PipeServer::Start(const PipeOptions& options, DWORD* error) {
  if (!impl_->stopped.load())
    return Fail(ERROR_ALREADY_INITIALIZED, error);
  if (!ValidName(options.name) || !options.connections || options.connections > 8 || !options.queued_requests ||
      options.queued_requests > 16 || options.timeout_ms < 100 || options.timeout_ms > 30000)
    return Fail(ERROR_INVALID_PARAMETER, error);
  std::vector<BYTE> descriptor;
  if (!BuildPipeSecurity(options.broker_sid, options.client_sid, &descriptor, error))
    return false;
  SECURITY_ATTRIBUTES security = {sizeof(security), descriptor.data(), FALSE};
  try {
    impl_->options = options;
    impl_->pipes.reserve(options.connections);
    impl_->threads.reserve(options.connections);
  } catch (const std::exception&) {
    return Fail(ERROR_NOT_ENOUGH_MEMORY, error);
  }
  for (size_t i = 0; i < options.connections; ++i) {
    const HANDLE pipe = CreateNamedPipeW(options.name.c_str(),
                                         PIPE_ACCESS_DUPLEX | FILE_FLAG_OVERLAPPED | (i ? 0 : FILE_FLAG_FIRST_PIPE_INSTANCE),
                                         PIPE_TYPE_BYTE | PIPE_READMODE_BYTE | PIPE_WAIT | PIPE_REJECT_REMOTE_CLIENTS,
                                         static_cast<DWORD>(options.connections),
                                         65536,
                                         65536,
                                         options.timeout_ms,
                                         &security);
    if (pipe == INVALID_HANDLE_VALUE) {
      const DWORD saved = GetLastError();
      Stop();
      return Fail(saved, error);
    }
    impl_->pipes.push_back(pipe);
  }
  impl_->stopped.store(false);
  try {
    for (const HANDLE pipe : impl_->pipes)
      impl_->threads.emplace_back([this, pipe] {
        try {
          impl_->Serve(pipe);
        } catch (...) {
          DisconnectNamedPipe(pipe);
        }
      });
  } catch (...) {
    Stop();
    return Fail(ERROR_NOT_ENOUGH_MEMORY, error);
  }
  if (error)
    *error = ERROR_SUCCESS;
  return true;
}

void PipeServer::Stop() {
  impl_->stopped.store(true);
  for (const HANDLE pipe : impl_->pipes)
    CancelIoEx(pipe, nullptr);
  {
    std::lock_guard<std::mutex> lock(impl_->queue_mutex);
    for (const auto& request : impl_->queue)
      request->changed.notify_all();
  }
  for (auto& thread : impl_->threads)
    if (thread.joinable())
      thread.join();
  impl_->threads.clear();
  for (const HANDLE pipe : impl_->pipes)
    CloseHandle(pipe);
  impl_->pipes.clear();
  std::lock_guard<std::mutex> lock(impl_->queue_mutex);
  impl_->queue.clear();
}

size_t PipeServer::Queued() const {
  std::lock_guard<std::mutex> lock(impl_->queue_mutex);
  return impl_->queue.size();
}

size_t PipeServer::Poll(IpcDispatcher& dispatcher, size_t maximum) {
  return Poll(
      [&](const PipePeer& peer, const std::string& bytes) {
        return dispatcher.Handle(peer.caller, bytes);
      },
      maximum);
}

size_t PipeServer::Poll(const Handler& handler, size_t maximum) {
  size_t count = 0, examined = 0;
  maximum = std::min<size_t>(maximum, 16);
  while (examined < maximum && !impl_->stopped.load()) {
    std::shared_ptr<Impl::Pending> request;
    {
      std::lock_guard<std::mutex> lock(impl_->queue_mutex);
      if (impl_->queue.empty())
        break;
      request = impl_->queue.front();
      impl_->queue.pop_front();
      ++examined;
    }
    {
      std::lock_guard<std::mutex> lock(request->mutex);
      if (request->abandoned || GetTickCount64() >= request->deadline)
        continue;
    }
    // Once dispatch begins it can commit even if the peer disappears. Its
    // durable receipt makes the ambiguous response safe to retry.
    const auto response = handler(request->peer, request->payload);
    {
      std::lock_guard<std::mutex> lock(request->mutex);
      request->reply = contracts::Serialize(response);
      request->ready = true;
    }
    request->changed.notify_one();
    ++count;
  }
  return count;
}

PipeClient::PipeClient(const ServerTrust& trust) : service_name_(trust.service_name), allow_stopping_(trust.allow_stopping) {
  if (trust.process && !trust.service_name.empty())
    service_name_.clear();
  if (trust.process && trust.service_name.empty()) {
    HANDLE duplicate = nullptr;
    if (DuplicateHandle(
            GetCurrentProcess(), trust.process, GetCurrentProcess(), &duplicate, PROCESS_QUERY_LIMITED_INFORMATION | SYNCHRONIZE, FALSE, 0))
      process_ = duplicate;
  }
}

PipeClient::~PipeClient() {
  if (process_)
    CloseHandle(process_);
}

bool PipeClient::Call(const std::wstring& name,
                      const contracts::Request& request,
                      contracts::Response* response,
                      DWORD timeout_ms,
                      const std::atomic_bool* cancelled,
                      DWORD* error) {
  if (!ValidName(name) || !response || (!process_ && service_name_.empty()) || timeout_ms < 100 || timeout_ms > 30000 ||
      !contracts::IsStableId(request.request_id))
    return Fail(ERROR_INVALID_PARAMETER, error);
  const auto bytes = contracts::Serialize(request);
  if (bytes.empty() || bytes.size() > contracts::kMaximumFrame)
    return Fail(ERROR_INVALID_DATA, error);
  const uint64_t deadline = GetTickCount64() + timeout_ms;
  HANDLE pipe = INVALID_HANDLE_VALUE;
  while (!Aborted(cancelled, deadline, error)) {
    pipe = CreateFileW(name.c_str(),
                       FILE_READ_DATA | FILE_WRITE_DATA | FILE_READ_ATTRIBUTES | FILE_WRITE_ATTRIBUTES | SYNCHRONIZE,
                       0,
                       nullptr,
                       OPEN_EXISTING,
                       FILE_FLAG_OVERLAPPED | SECURITY_SQOS_PRESENT | SECURITY_IDENTIFICATION,
                       nullptr);
    if (pipe != INVALID_HANDLE_VALUE)
      break;
    const DWORD native_error = GetLastError();
    if (native_error != ERROR_PIPE_BUSY && native_error != ERROR_FILE_NOT_FOUND)
      return Fail(native_error, error);
    // Bounded cancellable connection wait. WaitNamedPipe does not help when
    // the first server instance has not appeared yet.
    if (native_error == ERROR_PIPE_BUSY)
      WaitNamedPipeW(name.c_str(), 25);
    else
      std::this_thread::sleep_for(std::chrono::milliseconds(10));
  }
  if (pipe == INVALID_HANDLE_VALUE)
    return false;
  Handle connection(pipe);
  DWORD expected_pid = 0;
  if (!service_name_.empty() && !ServicePid(service_name_, &expected_pid, allow_stopping_))
    return Fail(GetLastError(), error);
  Handle server_pin(service_name_.empty() ? nullptr : OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION | SYNCHRONIZE, FALSE, expected_pid));
  if (!service_name_.empty() && !server_pin.get())
    return Fail(GetLastError(), error);
  if (!VerifyServer(pipe, process_ ? process_ : server_pin.get(), service_name_, allow_stopping_, error) ||
      Aborted(cancelled, deadline, error))
    return false;
  if (!WriteFrame(pipe, bytes, cancelled, deadline, error))
    return false;
  std::string reply;
  if (!ReadFrame(pipe, &reply, cancelled, deadline, error))
    return false;
  contracts::Response candidate;
  if (!contracts::ParseResponse(reply, &candidate) || candidate.request_id != request.request_id)
    return Fail(ERROR_INVALID_DATA, error);
  *response = std::move(candidate);
  if (error)
    *error = ERROR_SUCCESS;
  return true;
}
}  // namespace service
}  // namespace backup
