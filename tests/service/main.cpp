#include "stdafx.h"

#include <sddl.h>

#include <array>
#include <atomic>
#include <iostream>
#include <limits>
#include <memory>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

#include "../../contracts/ownership.h"
#include "../../service/platform_probe.h"
#include "../../service/windows_identity.h"

namespace {
namespace contracts = backup::contracts;
namespace service = backup::service;
using Handle = std::unique_ptr<void, decltype(&CloseHandle)>;
constexpr char kOwner[] = "S-1-5-21-100-200-300-1001";
constexpr char kOther[] = "S-1-5-21-100-200-300-1002";
constexpr char kId[] = "12345678-1234-4234-8234-123456789abc";
constexpr char kOtherId[] = "12345678-1234-4234-8234-123456789abd";
size_t checks = 0;

void Check(bool condition, const char* message) {
  ++checks;
  if (!condition)
    throw std::runtime_error(message);
}

bool Same(const contracts::ScheduleIdentity& a, const contracts::ScheduleIdentity& b) {
  return a.schedule_id == b.schedule_id && a.owner_sid == b.owner_sid && a.revision == b.revision;
}

void TestOwnership() {
  const contracts::ScheduleIdentity schedule{kId, kOwner, 7};
  const contracts::Operation operations[] = {contracts::Operation::read,
                                             contracts::Operation::update,
                                             contracts::Operation::remove,
                                             contracts::Operation::run,
                                             contracts::Operation::cancel,
                                             contracts::Operation::history,
                                             contracts::Operation::logs,
                                             contracts::Operation::subscribe,
                                             contracts::Operation::export_configuration};
  const contracts::CallerIdentity callers[] = {{kOwner, false}, {kOther, false}, {kOther, true}, {"", true}, {"invalid", true}};
  const bool allowed[] = {true, false, true, false, false};
  for (size_t index = 0; index < _countof(callers); ++index) {
    for (auto operation : operations)
      Check(contracts::CanAccess(callers[index], schedule, operation) == allowed[index], "owner/admin operation matrix");
    Check(!contracts::CanAccess(callers[index], schedule, static_cast<contracts::Operation>(999)), "unknown operation allowed");
  }
  // This is also the list/count/subscription filtering oracle: no foreign rows
  // may be sent to an ordinary UI, including names/owner labels/progress.
  const contracts::ScheduleIdentity rows[] = {schedule, {kOtherId, kOther, 1}};
  for (size_t index = 0; index < 3; ++index) {
    size_t visible = 0;
    for (const auto& row : rows)
      visible += contracts::CanAccess(callers[index], row, contracts::Operation::read) ? 1U : 0U;
    Check(visible == (index == 2 ? 2U : 1U), "owner-scoped catalog size");
  }

  contracts::ScheduleIdentity output{kOtherId, kOther, 99};
  Check(contracts::CreateIdentity(callers[0], kId, "", false, &output) == contracts::Result::ok && output.owner_sid == kOwner &&
            output.schedule_id == kId && output.revision == 1,
        "create did not bind authenticated owner");
  const auto before = output;
  Check(contracts::CreateIdentity(callers[0], kId, kOther, false, &output) == contracts::Result::ownership_change && Same(output, before),
        "normal create forged owner");
  Check(contracts::CreateIdentity(callers[0], kId, kOther, true, &output) == contracts::Result::not_found && Same(output, before),
        "ordinary create-for-owner accepted");
  Check(contracts::CreateIdentity(callers[2], kId, kOwner, true, &output) == contracts::Result::ok && output.owner_sid == kOwner,
        "admin create-for-owner lost target principal");
  Check(contracts::CreateIdentity(callers[2], kId, kOwner, false, &output) == contracts::Result::ownership_change &&
            output.owner_sid == kOwner,
        "admin create silently selected a foreign owner without explicit operation");
  Check(contracts::PrepareUpdate(callers[0], schedule, schedule, 7, &output) == contracts::Result::ok && output.revision == 8 &&
            output.owner_sid == kOwner,
        "valid revision advance");
  const auto unchanged = output;
  auto changed = schedule;
  changed.owner_sid = kOther;
  Check(
      contracts::PrepareUpdate(callers[2], schedule, changed, 7, &output) == contracts::Result::ownership_change && Same(output, unchanged),
      "administrator edit transferred owner implicitly");
  changed = schedule;
  changed.schedule_id = kOtherId;
  Check(
      contracts::PrepareUpdate(callers[0], schedule, changed, 7, &output) == contracts::Result::ownership_change && Same(output, unchanged),
      "edit changed stable ID");
  Check(contracts::PrepareUpdate(callers[0], schedule, schedule, 6, &output) == contracts::Result::conflict && Same(output, unchanged),
        "stale revision accepted or changed output");
  changed = schedule;
  ++changed.revision;
  Check(contracts::PrepareUpdate(callers[0], schedule, changed, 7, &output) == contracts::Result::conflict && Same(output, unchanged),
        "submitted revision ignored");
  Check(contracts::PrepareUpdate(callers[1], schedule, schedule, 6, &output) == contracts::Result::not_found && Same(output, unchanged),
        "foreign request disclosed revision or changed output");
  auto maximum = schedule;
  maximum.revision = static_cast<std::uint64_t>((std::numeric_limits<int64_t>::max)());
  Check(contracts::PrepareUpdate(callers[0], maximum, maximum, maximum.revision, &output) == contracts::Result::revision_exhausted &&
            Same(output, unchanged),
        "revision overflow");
  Check(!contracts::IsValid(contracts::ScheduleIdentity{kId, kOwner, 0}), "zero revision accepted");
}

void TestMetadata() {
  const char* invalid_sids[] = {"",
                                "S-1-5",
                                "S-2-5-21",
                                "s-1-5-21",
                                "S-1-05-21",
                                "S-1-5-01",
                                "S-1-5-",
                                "S-1-5--1",
                                "S-1-5-4294967296",
                                "S-1-281474976710656-1",
                                "S-1-5-21;FA",
                                "S-1-5-21 ",
                                "S-1-5-1-2-3-4-5-6-7-8-9-10-11-12-13-14-15-16"};
  for (auto* sid : invalid_sids)
    Check(!contracts::IsOwnerSid(sid), "malformed/noncanonical SID accepted");
  for (auto* sid : {kOwner, "S-1-12-1-1-2-3-4", "S-1-5-4294967295", "S-1-281474976710655-1"})
    Check(contracts::IsOwnerSid(sid), "valid canonical owner SID rejected");
  for (const auto& id : {std::string(),
                         std::string("00000000-0000-0000-0000-000000000000"),
                         std::string("12345678-1234-4234-8234-123456789abC"),
                         std::string(kId) + "x",
                         std::string("{01234567-1234-1234-1234-123456789abc}")})
    Check(!contracts::IsStableId(id), "malformed/noncanonical stable ID accepted");
  contracts::ScheduleIdentity original{kId, kOwner, 9007199254740993ULL};
  picojson::value saved;
  Check(contracts::SaveIdentity(original, &saved), "metadata save");
  picojson::value parsed;
  Check(picojson::parse(parsed, saved.serialize()).empty(), "metadata parse");
  contracts::ScheduleIdentity loaded;
  Check(contracts::LoadIdentity(parsed, &loaded) && loaded.schedule_id == kId && loaded.owner_sid == kOwner &&
            loaded.revision == 9007199254740993ULL,
        "metadata independent values or 64-bit precision");
  const auto baseline = loaded;
  const auto object = saved.get<picojson::object>();
  for (int fault = 0; fault < 10; ++fault) {
    auto candidate = object;
    if (fault == 0)
      candidate.erase("owner_sid");
    if (fault == 1)
      candidate["owner_sid"] = picojson::value(std::string("username is not identity"));
    if (fault == 2)
      candidate["revision"] = picojson::value(int64_t(0));
    if (fault == 3)
      candidate["revision"] = picojson::value(int64_t(-1));
    if (fault == 4)
      candidate["revision"] = picojson::value(1.5);
    if (fault == 5)
      candidate["revision"] = picojson::value(std::string("7"));
    if (fault == 6)
      candidate["schedule_id"] = picojson::value(std::string("invalid"));
    if (fault == 7)
      candidate["is_admin"] = picojson::value(true);
    if (fault == 8)
      candidate["caller_sid"] = picojson::value(std::string(kOther));
    if (fault == 9)
      candidate["owner_sid"] = picojson::value();
    Check(!contracts::LoadIdentity(picojson::value(candidate), &loaded) && Same(loaded, baseline), "bad metadata changed live state");
  }
  Check(!contracts::LoadIdentity(picojson::value(), &loaded) && Same(loaded, baseline), "null metadata accepted");
}

void TestEnrollmentAndLifecycle() {
  contracts::Enrollment enrollment{kOwner, kOwner, contracts::LogonMode::password, true, true, true};
  for (auto mode : {contracts::LogonMode::password, contracts::LogonMode::s4u, contracts::LogonMode::interactive}) {
    enrollment.logon = mode;
    for (int flags = 0; flags < 16; ++flags) {
      const bool signed_in = (flags & 1) != 0, unattended = (flags & 2) != 0, network = (flags & 4) != 0, efs = (flags & 8) != 0;
      auto expected = contracts::Readiness::ready;
      if (mode == contracts::LogonMode::s4u && (network || efs))
        expected = contracts::Readiness::restricted_logon;
      if (mode == contracts::LogonMode::interactive)
        expected = unattended  ? contracts::Readiness::interactive_only
                   : signed_in ? contracts::Readiness::ready
                               : contracts::Readiness::requires_sign_in;
      Check(contracts::CheckEnrollment(enrollment, signed_in, unattended, network, efs) == expected, "enrollment readiness matrix");
    }
  }
  enrollment.logon = contracts::LogonMode::password;
  enrollment.task_validated = false;
  Check(contracts::CheckEnrollment(enrollment, false, true, true, true) == contracts::Readiness::unvalidated_task,
        "unvalidated task launched");
  enrollment.task_validated = true;
  enrollment.worker_sid = kOther;
  Check(contracts::CheckEnrollment(enrollment, false, true, true, true) == contracts::Readiness::identity_mismatch,
        "worker identity fallback");
  enrollment.worker_sid = kOwner;
  enrollment.credentials_available = false;
  Check(contracts::CheckEnrollment(enrollment, false, true, true, true) == contracts::Readiness::missing_credentials,
        "missing credentials fallback");
  enrollment.credentials_available = true;
  enrollment.batch_logon_right = false;
  Check(contracts::CheckEnrollment(enrollment, false, true, true, true) == contracts::Readiness::missing_batch_right,
        "batch-logon right ignored");
  enrollment.logon = static_cast<contracts::LogonMode>(999);
  Check(contracts::CheckEnrollment(enrollment, true, false, false, false) == contracts::Readiness::invalid, "unknown logon mode accepted");

  service::ServiceLifecycle lifecycle;
  Check(!lifecycle.CanAdmit() && !lifecycle.Started() && !lifecycle.FinishStop(true, true), "stopped service admitted/reported state");
  Check(lifecycle.BeginStart() && !lifecycle.BeginStart() && !lifecycle.CanAdmit(), "start pending state");
  Check(lifecycle.Started() && lifecycle.CanAdmit() && !lifecycle.BeginStart(), "running admission state");
  Check(lifecycle.RequestStop() && lifecycle.RequestStop() && !lifecycle.CanAdmit() && !lifecycle.Started(), "stop pending admitted work");
  for (auto facts : {std::array<bool, 2>{false, false}, {true, false}, {false, true}})
    Check(!lifecycle.FinishStop(facts[0], facts[1]) && lifecycle.state() == service::ServiceState::stop_pending,
          "stopped before join/flush");
  Check(lifecycle.FinishStop(true, true) && lifecycle.state() == service::ServiceState::stopped, "joined/flushed stop");
  Check(lifecycle.BeginStart() && lifecycle.RequestStop() && !lifecycle.Started() && lifecycle.FinishStop(true, true),
        "stop during startup");
}

Handle ProcessToken() {
  HANDLE token = nullptr;
  Check(OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY | TOKEN_DUPLICATE, &token), "open process token");
  return Handle(token, CloseHandle);
}

void NoImpersonation() {
  HANDLE token = nullptr;
  const BOOL opened = OpenThreadToken(GetCurrentThread(), TOKEN_QUERY, TRUE, &token);
  const DWORD error = opened ? ERROR_SUCCESS : GetLastError();
  if (opened)
    CloseHandle(token);
  Check(!opened && error == ERROR_NO_TOKEN, "request leaked impersonation");
}

contracts::CallerIdentity TestNativeIdentity() {
  const auto token = ProcessToken();
  DWORD error = 999;
  contracts::CallerIdentity caller;
  Check(service::ReadTokenIdentity(token.get(), &caller, &error) && error == ERROR_SUCCESS && contracts::IsOwnerSid(caller.sid),
        "token identity");
  const contracts::CallerIdentity sentinel{kOther, true};
  auto unchanged = sentinel;
  Check(!service::ReadTokenIdentity(nullptr, &unchanged, &error) && unchanged.sid == kOther && unchanged.elevated_administrator,
        "null token fell back to ambient identity");
  HANDLE query_only = nullptr;
  Check(OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &query_only), "query-only token fixture");
  Handle query_owner(query_only, CloseHandle);
  contracts::CallerIdentity queried;
  Check(service::ReadTokenIdentity(query_only, &queried, &error) && error == ERROR_SUCCESS && queried.sid == caller.sid &&
            queried.elevated_administrator == caller.elevated_administrator,
        "query-only authentication unexpectedly requires token duplication");
  HANDLE no_query = nullptr;
  Check(OpenProcessToken(GetCurrentProcess(), TOKEN_DUPLICATE, &no_query), "nonquery token fixture");
  Handle no_query_owner(no_query, CloseHandle);
  Check(!service::ReadTokenIdentity(no_query, &unchanged, &error) && error == ERROR_ACCESS_DENIED && unchanged.sid == kOther &&
            unchanged.elevated_administrator,
        "token failure lost native error or partially published identity");
  BYTE admin[SECURITY_MAX_SID_SIZE] = {};
  DWORD size = sizeof(admin);
  Check(CreateWellKnownSid(WinBuiltinAdministratorsSid, nullptr, admin, &size), "administrator SID");
  SID_AND_ATTRIBUTES disabled{admin, 0};
  HANDLE restricted = nullptr;
  Check(CreateRestrictedToken(token.get(), DISABLE_MAX_PRIVILEGE, 1, &disabled, 0, nullptr, 0, nullptr, &restricted),
        "restricted token fixture");
  Handle restricted_owner(restricted, CloseHandle);
  contracts::CallerIdentity filtered;
  Check(service::ReadTokenIdentity(restricted, &filtered, &error) && filtered.sid == caller.sid && !filtered.elevated_administrator,
        "filtered/restricted token retained administrator view");
  contracts::ScheduleIdentity foreign{kId, kOther, 1};
  Check(!contracts::CanAccess(filtered, foreign, contracts::Operation::read), "restricted native identity read foreign schedule");
  std::string first, second;
  Check(service::NewStableId(&first, &error) && service::NewStableId(&second, &error) && first != second && contracts::IsStableId(first) &&
            contracts::IsStableId(second),
        "native stable IDs");
  NoImpersonation();
  return caller;
}

void TestPipeSecurity(const contracts::CallerIdentity& caller) {
  std::vector<BYTE> descriptor;
  DWORD error = 0;
  Check(service::BuildPipeSecurity("S-1-5-19", caller.sid, &descriptor, &error), "pipe descriptor");
  BOOL present = FALSE, defaulted = FALSE;
  PACL acl = nullptr;
  Check(GetSecurityDescriptorDacl(descriptor.data(), &present, &acl, &defaulted) && present && acl && acl->AceCount == 4,
        "explicit pipe DACL");
  SECURITY_DESCRIPTOR_CONTROL control = 0;
  DWORD revision = 0;
  Check(GetSecurityDescriptorControl(descriptor.data(), &control, &revision) && (control & SE_DACL_PROTECTED),
        "pipe DACL inherits permissions");
  PSID client = nullptr;
  Check(ConvertStringSidToSidA(caller.sid.c_str(), &client), "client SID fixture");
  std::unique_ptr<void, decltype(&LocalFree)> client_owner(client, LocalFree);
  bool found = false;
  const std::string principals[] = {"S-1-5-18", "S-1-5-32-544", "S-1-5-19", caller.sid};
  for (DWORD index = 0; index < acl->AceCount; ++index) {
    void* raw = nullptr;
    Check(GetAce(acl, index, &raw), "pipe ACE");
    const auto* ace = static_cast<const ACCESS_ALLOWED_ACE*>(raw);
    Check(ace->Header.AceType == ACCESS_ALLOWED_ACE_TYPE, "unexpected pipe ACE type");
    LPSTR text = nullptr;
    Check(ConvertSidToStringSidA(const_cast<DWORD*>(&ace->SidStart), &text), "pipe ACE SID");
    std::unique_ptr<void, decltype(&LocalFree)> text_owner(text, LocalFree);
    Check(std::string(text) == principals[index], "unexpected principal granted pipe access");
    if (index < 3)
      Check(ace->Mask == FILE_ALL_ACCESS, "broker/system/admin rights");
    if (EqualSid(const_cast<DWORD*>(&ace->SidStart), client)) {
      found = true;
      Check(ace->Mask == (FILE_READ_DATA | FILE_WRITE_DATA | FILE_READ_ATTRIBUTES | FILE_WRITE_ATTRIBUTES | SYNCHRONIZE) &&
                !(ace->Mask & FILE_CREATE_PIPE_INSTANCE),
            "client can create pipe server instances");
    }
  }
  Check(found, "client missing from pipe DACL");
  const auto saved = descriptor;
  Check(!service::BuildPipeSecurity(caller.sid, caller.sid, &descriptor, &error) && descriptor == saved, "same broker/client SID accepted");
  Check(!service::BuildPipeSecurity("S-1-5-19", std::string(kOwner) + ")(A;;FA;;;WD)", &descriptor, &error) && descriptor == saved,
        "SDDL injection accepted");
}

void WaitOperation(HANDLE file, OVERLAPPED* operation) {
  const DWORD waited = WaitForSingleObject(operation->hEvent, 5000);
  if (waited != WAIT_OBJECT_0)
    CancelIoEx(file, operation);
  DWORD transferred = 0;
  const BOOL completed = GetOverlappedResult(file, operation, &transferred, TRUE);
  Check(waited == WAIT_OBJECT_0 && completed, "bounded pipe operation");
}

void TestNativePipe(const contracts::CallerIdentity& expected) {
  DWORD error = 0;
  std::string id;
  Check(service::NewStableId(&id, &error), "pipe fixture ID");
  const auto name = L"\\\\.\\pipe\\BackUpTime.Phase1." + std::wstring(id.begin(), id.end());
  std::vector<BYTE> descriptor;
  Check(service::BuildPipeSecurity("S-1-5-19", expected.sid, &descriptor, &error), "native pipe security");
  SECURITY_ATTRIBUTES attributes{sizeof(attributes), descriptor.data(), FALSE};
  Handle pipe(CreateNamedPipeW(name.c_str(),
                               PIPE_ACCESS_DUPLEX | FILE_FLAG_OVERLAPPED | FILE_FLAG_FIRST_PIPE_INSTANCE,
                               PIPE_TYPE_MESSAGE | PIPE_READMODE_MESSAGE | PIPE_WAIT | PIPE_REJECT_REMOTE_CLIENTS,
                               1,
                               4096,
                               4096,
                               0,
                               &attributes),
              CloseHandle);
  Check(pipe.get() != INVALID_HANDLE_VALUE, "create exclusive local pipe");
  Handle second(CreateNamedPipeW(name.c_str(),
                                 PIPE_ACCESS_DUPLEX | FILE_FLAG_OVERLAPPED | FILE_FLAG_FIRST_PIPE_INSTANCE,
                                 PIPE_TYPE_MESSAGE | PIPE_WAIT | PIPE_REJECT_REMOTE_CLIENTS,
                                 1,
                                 4096,
                                 4096,
                                 0,
                                 &attributes),
                CloseHandle);
  Check(second.get() == INVALID_HANDLE_VALUE && GetLastError() == ERROR_ACCESS_DENIED, "pipe server name was not exclusive");
  second.release();  // INVALID_HANDLE_VALUE is not owned.
  Handle event(CreateEvent(nullptr, TRUE, FALSE, nullptr), CloseHandle);
  Handle release(CreateEvent(nullptr, TRUE, FALSE, nullptr), CloseHandle);
  Check(event && release, "pipe fixture events");
  OVERLAPPED operation = {};
  operation.hEvent = event.get();
  const BOOL connected = ConnectNamedPipe(pipe.get(), &operation);

  struct CancelOperation {
    HANDLE file;
    OVERLAPPED* operation;

    ~CancelOperation() {
      if (CancelIoEx(file, operation)) {
        DWORD transferred = 0;
        GetOverlappedResult(file, operation, &transferred, TRUE);
      }
    }
  } cancel{pipe.get(), &operation};

  Check(connected || GetLastError() == ERROR_IO_PENDING, "start pipe connection");
  std::atomic<DWORD> client_error{ERROR_SUCCESS};
  std::thread client([&] {
    Handle connection(CreateFileW(name.c_str(),
                                  FILE_READ_DATA | FILE_WRITE_DATA | SYNCHRONIZE,
                                  0,
                                  nullptr,
                                  OPEN_EXISTING,
                                  SECURITY_SQOS_PRESENT | SECURITY_IDENTIFICATION,
                                  nullptr),
                      CloseHandle);
    if (connection.get() == INVALID_HANDLE_VALUE) {
      client_error = GetLastError();
      connection.release();
      return;
    }
    DWORD written = 0;
    if (!WriteFile(connection.get(), "x", 1, &written, nullptr) || written != 1)
      client_error = GetLastError();
    if (WaitForSingleObject(release.get(), 5000) != WAIT_OBJECT_0)
      client_error = ERROR_TIMEOUT;
  });

  struct JoinClient {
    HANDLE release;
    std::thread& client;

    ~JoinClient() {
      SetEvent(release);
      if (client.joinable())
        client.join();
    }
  } cleanup{release.get(), client};

  WaitOperation(pipe.get(), &operation);
  ResetEvent(event.get());
  operation = {};
  operation.hEvent = event.get();
  char byte = 0;
  DWORD read = 0;
  const BOOL received = ReadFile(pipe.get(), &byte, 1, &read, &operation);
  Check(received || GetLastError() == ERROR_IO_PENDING, "start pipe read");
  if (!received)
    WaitOperation(pipe.get(), &operation);
  Check(byte == 'x', "pipe handshake content");
  contracts::CallerIdentity caller;
  Check(service::ReadPipeIdentity(pipe.get(), &caller, &error) && caller.sid == expected.sid &&
            caller.elevated_administrator == expected.elevated_administrator,
        "authenticated pipe identity");
  NoImpersonation();
  auto unchanged = caller;
  Check(!service::ReadPipeIdentity(event.get(), &unchanged, &error) && unchanged.sid == caller.sid,
        "invalid pipe used ambient broker token");
  NoImpersonation();
  const auto process_token = ProcessToken();
  HANDLE impersonation_token = nullptr;
  Check(DuplicateToken(process_token.get(), SecurityIdentification, &impersonation_token), "nested impersonation fixture token");
  Handle impersonation_owner(impersonation_token, CloseHandle);
  Check(SetThreadToken(nullptr, impersonation_token), "nested impersonation fixture");
  {
    struct RevertOnExit {
      ~RevertOnExit() {
        if (!RevertToSelf())
          std::terminate();
      }
    } revert;

    Check(
        !service::ReadPipeIdentity(pipe.get(), &unchanged, &error) && error == ERROR_BAD_IMPERSONATION_LEVEL && unchanged.sid == caller.sid,
        "nested impersonation accepted or published identity");
    HANDLE retained = nullptr;
    Check(OpenThreadToken(GetCurrentThread(), TOKEN_QUERY, TRUE, &retained), "nested rejection discarded previous thread token");
    CloseHandle(retained);
  }
  NoImpersonation();
  SetEvent(release.get());
  client.join();
  // cleanup must remain valid on exceptions, but the normal path already joined.
  Check(client_error == ERROR_SUCCESS, "pipe client failed");
}

void PrintProbe(const contracts::CallerIdentity& caller) {
  const auto platform = service::ProbePlatform();
  picojson::object output;
  output["schema_version"] = picojson::value(int64_t(1));
  output["caller_sid"] = picojson::value(caller.sid);
  output["elevated_administrator"] = picojson::value(caller.elevated_administrator);
  output["scm_error"] = picojson::value(static_cast<int64_t>(platform.scm_error));
  output["task_scheduler_hresult"] = picojson::value(static_cast<int64_t>(platform.task_scheduler_hresult));
  output["device_configret"] = picojson::value(static_cast<int64_t>(platform.device_configret));
  output["multi_account_qualified"] = picojson::value(false);
  output["unattended_launch_qualified"] = picojson::value(false);
  std::cout << picojson::value(output).serialize() << '\n';
}
}  // namespace

int main(int argc, char** argv) {
  try {
    const auto caller = TestNativeIdentity();
    if (argc == 2 && std::string(argv[1]) == "--probe") {
      PrintProbe(caller);
      return 0;
    }
    if (argc != 1)
      throw std::runtime_error("unknown service-boundary test mode");
    TestOwnership();
    TestMetadata();
    TestEnrollmentAndLifecycle();
    TestPipeSecurity(caller);
    TestNativePipe(caller);
    std::cout << "service boundary: " << checks << " checks passed; current/restricted tokens and local pipe, no MFC or installation\n";
    return 0;
  } catch (const std::exception& error) {
    std::cerr << "service boundary: " << error.what() << "; win32=" << GetLastError() << '\n';
    return 1;
  }
}
