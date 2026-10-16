#include "stdafx.h"

#include <objbase.h>
#include <shellapi.h>

#include <chrono>
#include <thread>

#include "owner_runtime.h"
#include "windows_host.h"
#include "windows_identity.h"

namespace {
int Run(int argc, wchar_t** argv) {
  using namespace backup;
  using namespace service;
  if (!SetDefaultDllDirectories(LOAD_LIBRARY_SEARCH_APPLICATION_DIR | LOAD_LIBRARY_SEARCH_SYSTEM32))
    return static_cast<int>(GetLastError());
  HANDLE raw = nullptr;
  if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY | TOKEN_DUPLICATE, &raw))
    return static_cast<int>(GetLastError());
  std::shared_ptr<void> token(raw, CloseHandle);
  contracts::CallerIdentity caller;
  DWORD error = 0;
  if (!ReadTokenIdentity(raw, &caller, &error) || !GrantBrokerQuery())
    return ERROR_ACCESS_DENIED;
  PipeClient client({kServiceName, nullptr, true});
  OwnerExchange exchange = [&](const contracts::Request& request, contracts::Response* response) {
    DWORD native_error = 0;
    return client.Call(kOwnerPipe, request, response, 1000, nullptr, &native_error);
  };
#ifdef BACKUP_SESSION_AGENT
  static_cast<void>(argv);
  if (argc != 1 || !OwnerProfileReady(caller.sid))
    return ERROR_INVALID_PARAMETER;
  DWORD session = 0;
  if (!ProcessIdToSessionId(GetCurrentProcessId(), &session) || !ActiveSession(caller.sid, session))
    return ERROR_NO_SUCH_LOGON_SESSION;
  for (;;) {
    contracts::Response response;
    if (!exchange({NewId(), contracts::Command::hello, {{"role", picojson::value(std::string("session"))}}}, &response) ||
        response.status != contracts::Status::ok)
      return ERROR_PIPE_NOT_CONNECTED;
    // Keep one registration and poll it until disconnect; a failed registration
    // never falls back to local execution or a different session.
    for (;;) {
      if (!exchange({NewId(), contracts::Command::subscribe, {{"role", picojson::value(std::string("session"))}}}, &response) ||
          response.status != contracts::Status::ok)
        return ERROR_PIPE_NOT_CONNECTED;
      if (!response.body.empty())
        RunSessionAction(response.body, exchange, DisplaySessionAction);
      std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
  }
#else
  if (argc != 3 || std::wstring(argv[1]) != L"--ticket" || !IsCapability(Utf8(argv[2])))
    return ERROR_INVALID_PARAMETER;
  const std::string ticket = Utf8(argv[2]);
  wchar_t image[32768] = {};
  const DWORD length = GetModuleFileNameW(nullptr, image, static_cast<DWORD>(std::size(image)));
  if (!length || length >= std::size(image))
    return ERROR_INVALID_NAME;
  const std::wstring directory = std::wstring(image).substr(0, std::wstring(image).find_last_of(L'\\'));
  return RunOwner(
      ticket,
      caller.sid,
      exchange,
      [&] {
        return std::make_unique<OwnerRuntime>(directory + L"\\7z.dll", ticket, exchange);
      },
      [&] {
        return OwnerProfileReady(caller.sid) ? ERROR_SUCCESS : GetLastError();
      });
#endif
}
}  // namespace

int WINAPI wWinMain(HINSTANCE, HINSTANCE, LPWSTR, int) {
  int count = 0;
  LPWSTR* arguments = CommandLineToArgvW(GetCommandLineW(), &count);
  if (!arguments)
    return ERROR_INVALID_PARAMETER;
  int result = ERROR_UNHANDLED_EXCEPTION;
  const HRESULT initialized = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
  try {
    if (SUCCEEDED(initialized))
      result = Run(count, arguments);
  } catch (...) {}
  if (SUCCEEDED(initialized))
    CoUninitialize();
  LocalFree(arguments);
  return result;
}
