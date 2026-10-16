#include "stdafx.h"

#include <aclapi.h>
#include <sddl.h>
#include <shlobj.h>
#include <userenv.h>
#include <wtsapi32.h>

#include <algorithm>
#include <stdexcept>

#include "windows_host.h"
#include "windows_identity.h"

namespace backup {
namespace service {
namespace {
template <typename T>
const T& Json(const picojson::value& value) {
  if (!value.is<T>())
    throw std::invalid_argument("config type");
  return value.get<T>();
}

std::string SidText(PSID sid) {
  LPSTR text = nullptr;
  if (!sid || !IsValidSid(sid) || !ConvertSidToStringSidA(sid, &text))
    return {};
  const std::string value(text);
  LocalFree(text);
  return value;
}

bool Fail(DWORD error) {
  SetLastError(error);
  return false;
}

const std::string installer = "S-1-5-80-956008885-3418522649-1831038044-1853292631-2271478464";

std::set<std::string> Writers(const HostConfig& config) {
  return {"S-1-5-18", "S-1-5-32-544", installer, config.broker_sid, config.service_sid};
}

std::wstring ModuleDirectory() {
  wchar_t path[32768] = {};
  const DWORD size = GetModuleFileNameW(nullptr, path, static_cast<DWORD>(std::size(path)));
  if (!size || size >= std::size(path))
    return {};
  return std::wstring(path).substr(0, std::wstring(path).find_last_of(L'\\'));
}

bool ReadToken(contracts::CallerIdentity* caller, std::shared_ptr<void>* token) {
  HANDLE raw = nullptr;
  if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY | TOKEN_DUPLICATE, &raw))
    return false;
  token->reset(raw, CloseHandle);
  DWORD error = 0;
  return ReadTokenIdentity(raw, caller, &error);
}
}  // namespace

std::string AccountSid(const std::wstring& account) {
  const auto sid = Utf8(account);
  if (contracts::IsOwnerSid(sid))
    return sid;
  DWORD bytes = 0, names = 0;
  SID_NAME_USE use = SidTypeUnknown;
  LookupAccountNameW(nullptr, account.c_str(), nullptr, &bytes, nullptr, &names, &use);
  if (GetLastError() != ERROR_INSUFFICIENT_BUFFER || bytes > 65536 || names > 32768)
    return {};
  std::vector<BYTE> data(bytes);
  std::vector<wchar_t> domain(names);
  if (!LookupAccountNameW(nullptr, account.c_str(), data.data(), &bytes, domain.data(), &names, &use))
    return {};
  return SidText(data.data());
}

bool TrustedDescriptor(PSECURITY_DESCRIPTOR descriptor, bool directory, const std::set<std::string>& writers) {
  if (!descriptor || !IsValidSecurityDescriptor(descriptor))
    return false;
  PSID owner = nullptr;
  BOOL defaulted = FALSE;
  if (!GetSecurityDescriptorOwner(descriptor, &owner, &defaulted) || !writers.count(SidText(owner)))
    return false;
  PACL acl = nullptr;
  BOOL present = FALSE;
  if (!GetSecurityDescriptorDacl(descriptor, &present, &acl, &defaulted) || !present || !acl || !IsValidAcl(acl))
    return false;
  DWORD dangerous = FILE_WRITE_DATA | FILE_WRITE_EA | FILE_WRITE_ATTRIBUTES | DELETE | WRITE_DAC | WRITE_OWNER | GENERIC_WRITE |
                    GENERIC_ALL | MAXIMUM_ALLOWED;
  dangerous |= directory ? FILE_DELETE_CHILD : FILE_APPEND_DATA;
  for (DWORD i = 0; i < acl->AceCount; ++i) {
    void* raw = nullptr;
    if (!GetAce(acl, i, &raw))
      return false;
    const auto* header = static_cast<ACE_HEADER*>(raw);
    if (header->AceFlags & INHERIT_ONLY_ACE)
      continue;
    if (header->AceType == ACCESS_DENIED_ACE_TYPE || header->AceType == SYSTEM_AUDIT_ACE_TYPE)
      continue;
    if (header->AceType != ACCESS_ALLOWED_ACE_TYPE)
      return false;
    const auto* ace = static_cast<ACCESS_ALLOWED_ACE*>(raw);
    if ((ace->Mask & dangerous) && !writers.count(SidText(const_cast<DWORD*>(&ace->SidStart))))
      return false;
  }
  return true;
}

bool ProtectedPaths::Pin(const std::wstring& path, bool directory, const std::set<std::string>& writers) {
  struct PreserveError {
    DWORD value = ERROR_SUCCESS;

    ~PreserveError() {
      if (value)
        SetLastError(value);
    }
  } failure;

  file_ops::ResetFailureDiagnostic();
  const auto failed = [&](const wchar_t* stage, const std::wstring& part, DWORD error) {
    failure.value = error ? error : ERROR_INVALID_DATA;
    return file_ops::Fail(stage, part, failure.value);
  };
  std::wstring ordinary;
  if (!file_ops::OrdinaryPath(path.c_str(), &ordinary) || ordinary.size() < 3 || ordinary[1] != L':' ||
      GetDriveTypeW(ordinary.substr(0, 3).c_str()) == DRIVE_REMOTE)
    return failed(L"protected_path_syntax", path, ERROR_ACCESS_DENIED);
  std::vector<std::shared_ptr<void>> candidate;
  size_t position = 3;
  for (;;) {
    const bool last = position >= ordinary.size();
    const auto part = last ? ordinary : ordinary.substr(0, position);
    const bool is_directory = !last || directory;
    HANDLE raw = CreateFileW(part.c_str(),
                             READ_CONTROL | FILE_READ_ATTRIBUTES | (is_directory ? FILE_LIST_DIRECTORY : FILE_READ_DATA),
                             FILE_SHARE_READ | (is_directory ? FILE_SHARE_WRITE : 0),
                             nullptr,
                             OPEN_EXISTING,
                             FILE_FLAG_OPEN_REPARSE_POINT | (is_directory ? FILE_FLAG_BACKUP_SEMANTICS : 0),
                             nullptr);
    if (raw == INVALID_HANDLE_VALUE)
      return failed(L"protected_path_open", part, GetLastError());
    auto handle = std::shared_ptr<void>(raw, CloseHandle);
    BY_HANDLE_FILE_INFORMATION info = {};
    PSECURITY_DESCRIPTOR descriptor = nullptr;
    const DWORD queried = GetSecurityInfo(
        raw, SE_FILE_OBJECT, OWNER_SECURITY_INFORMATION | DACL_SECURITY_INFORMATION, nullptr, nullptr, nullptr, nullptr, &descriptor);
    const bool valid = GetFileInformationByHandle(raw, &info) && !(info.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) &&
                       ((info.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0) == is_directory &&
                       (is_directory || info.nNumberOfLinks == 1) && queried == ERROR_SUCCESS &&
                       TrustedDescriptor(descriptor, is_directory, writers);
    if (descriptor)
      LocalFree(descriptor);
    if (!valid)
      return failed(L"protected_path_identity_acl", part, ERROR_ACCESS_DENIED);
    candidate.push_back(std::move(handle));
    if (last)
      break;
    const auto next = ordinary.find(L'\\', position);
    position = next == std::wstring::npos ? ordinary.size() : next + 1;
  }
  handles_.insert(handles_.end(), candidate.begin(), candidate.end());
  return true;
}

bool ParseHostConfig(const std::string& bytes, HostConfig* config) {
  if (!config || !contracts::IsOwnerSid(config->broker_sid) || bytes.size() > 262144)
    return Fail(ERROR_INVALID_DATA);
  HostConfig candidate = *config;
  candidate.tasks.clear();
  candidate.power_grants.clear();
  picojson::value value;
  if (!contracts::ParseJson(bytes, &value) || !value.is<picojson::object>())
    return Fail(ERROR_INVALID_DATA);
  try {
    const auto& root = Json<picojson::object>(value);
    if (root.size() != 4 || Json<int64_t>(root.at("schema_version")) != 1 ||
        Json<std::string>(root.at("broker_sid")) != candidate.broker_sid)
      return Fail(ERROR_INVALID_DATA);
    for (const auto& entry : Json<picojson::array>(root.at("owners"))) {
      const auto& owner = Json<picojson::object>(entry);
      const auto sid = Json<std::string>(owner.at("owner_sid"));
      if (owner.size() != 1 || !contracts::IsOwnerSid(sid) || sid == candidate.broker_sid || sid == "S-1-5-18" || sid == "S-1-5-19" ||
          sid == "S-1-5-20" || !candidate.tasks.emplace(sid, L"\\CEZEO\\BackUpTime\\" + Wide(sid)).second || candidate.tasks.size() > 1024)
        return Fail(ERROR_INVALID_DATA);
    }
    for (const auto& entry : Json<picojson::array>(root.at("power_grants"))) {
      const auto& grant = Json<picojson::object>(entry);
      PowerGrant power{Json<std::string>(grant.at("owner_sid")),
                       Json<std::string>(grant.at("schedule_id")),
                       Json<std::string>(grant.at("action_id")),
                       Json<std::string>(grant.at("digest")),
                       static_cast<uint64_t>(Json<int64_t>(grant.at("revision")))};
      if (grant.size() != 5 || !candidate.tasks.count(power.owner_sid) || !contracts::IsStableId(power.schedule_id) ||
          !contracts::IsStableId(power.action_id) || !power.revision || power.revision > INT64_MAX || power.digest.size() != 64 ||
          !std::all_of(power.digest.begin(),
                       power.digest.end(),
                       [](char c) {
                         return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f');
                       }) ||
          candidate.power_grants.size() >= 1024)
        return Fail(ERROR_INVALID_DATA);
      candidate.power_grants.push_back(std::move(power));
    }
  } catch (...) {
    return Fail(ERROR_INVALID_DATA);
  }
  *config = std::move(candidate);
  return true;
}

bool ReadHostConfig(HostConfig* config, ProtectedPaths* pins) {
  if (!config || !pins)
    return false;
  HostConfig candidate;
  candidate.directory = ModuleDirectory();
  if (candidate.directory.empty())
    return false;
  candidate.service_sid = AccountSid(std::wstring(L"NT SERVICE\\") + kServiceName);
  HANDLE token_raw = nullptr;
  if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY | TOKEN_DUPLICATE, &token_raw))
    return false;
  std::shared_ptr<void> token(token_raw, CloseHandle);
  contracts::CallerIdentity caller;
  DWORD error = 0;
  if (!ReadTokenIdentity(token_raw, &caller, &error))
    return Fail(error);
  candidate.broker_sid = caller.sid;
  if (candidate.service_sid.empty() || !VerifyBroker(candidate))
    return false;
  PWSTR program_data = nullptr;
  if (FAILED(SHGetKnownFolderPath(FOLDERID_ProgramData, KF_FLAG_DONT_VERIFY, nullptr, &program_data)))
    return false;
  candidate.root = std::wstring(program_data) + L"\\CEZEO software\\BackUpTime";
  CoTaskMemFree(program_data);
  const auto config_path = candidate.root + L"\\service.json";
  candidate.worker = candidate.directory + L"\\BackUp.Worker.exe";
  candidate.session = candidate.directory + L"\\BackUp.Session.exe";
  const auto trusted = Writers(candidate);
  if (!pins->Pin(candidate.root, true, trusted) || !pins->Pin(config_path, false, trusted) ||
      !pins->Pin(candidate.worker, false, trusted) || !pins->Pin(candidate.session, false, trusted) ||
      !pins->Pin(candidate.directory + L"\\BackUp.Service.exe", false, trusted))
    return false;
  const auto archive = candidate.directory + L"\\7z.dll";
  const DWORD attributes = GetFileAttributesW(archive.c_str());
  if (attributes != INVALID_FILE_ATTRIBUTES && !pins->Pin(archive, false, trusted))
    return false;
  if (attributes == INVALID_FILE_ATTRIBUTES && GetLastError() != ERROR_FILE_NOT_FOUND)
    return false;
  HANDLE input =
      CreateFileW(config_path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
  if (input == INVALID_HANDLE_VALUE)
    return false;
  std::shared_ptr<void> file(input, CloseHandle);
  LARGE_INTEGER size = {};
  if (!GetFileSizeEx(input, &size) || size.QuadPart <= 0 || size.QuadPart > 262144)
    return Fail(ERROR_INVALID_DATA);
  std::string bytes(static_cast<size_t>(size.QuadPart), '\0');
  DWORD read = 0;
  if (!ReadFile(input, bytes.data(), static_cast<DWORD>(bytes.size()), &read, nullptr) || read != bytes.size())
    return Fail(ERROR_INVALID_DATA);
  if (!ParseHostConfig(bytes, &candidate))
    return false;
  *config = std::move(candidate);
  return true;
}

bool ValidateControlPaths(const HostConfig& config) {
  ProtectedPaths pins;
  const auto writers = Writers(config);
  for (const auto& item : std::vector<std::pair<std::wstring, bool>>{
           {L"state", true}, {L"state\\coordinator.json", false}, {L"coordinator.lock", false}, {L"file-actions.lease", false}}) {
    const auto path = config.root + L"\\" + item.first;
    if (GetFileAttributesW(path.c_str()) == INVALID_FILE_ATTRIBUTES) {
      const DWORD error = GetLastError();
      if (error != ERROR_FILE_NOT_FOUND && error != ERROR_PATH_NOT_FOUND)
        return false;
    } else if (!pins.Pin(path, item.second, writers))
      return false;
  }
  return true;
}

bool GrantLeaseOwners(const HostConfig& config, const std::wstring& path) {
  HANDLE raw = CreateFileW(path.c_str(),
                           READ_CONTROL | WRITE_DAC | FILE_READ_ATTRIBUTES,
                           FILE_SHARE_READ | FILE_SHARE_WRITE,
                           nullptr,
                           OPEN_EXISTING,
                           FILE_FLAG_OPEN_REPARSE_POINT,
                           nullptr);
  if (raw == INVALID_HANDLE_VALUE)
    return false;
  std::shared_ptr<void> file(raw, CloseHandle);
  BY_HANDLE_FILE_INFORMATION info = {};
  if (!GetFileInformationByHandle(raw, &info) || info.nNumberOfLinks != 1 ||
      (info.dwFileAttributes & (FILE_ATTRIBUTE_REPARSE_POINT | FILE_ATTRIBUTE_DIRECTORY)))
    return Fail(ERROR_ACCESS_DENIED);
  std::string sddl = "D:P(A;;FA;;;SY)(A;;FA;;;BA)(A;;FA;;;" + config.broker_sid + ")(A;;FA;;;" + config.service_sid + ")";
  for (const auto& owner : config.tasks)
    sddl += "(A;;GR;;;" + owner.first + ")";
  PSECURITY_DESCRIPTOR descriptor = nullptr;
  if (!ConvertStringSecurityDescriptorToSecurityDescriptorA(sddl.c_str(), SDDL_REVISION_1, &descriptor, nullptr))
    return false;
  PACL acl = nullptr;
  BOOL present = FALSE, defaulted = FALSE;
  const bool decoded = GetSecurityDescriptorDacl(descriptor, &present, &acl, &defaulted) && present && acl;
  const DWORD result =
      decoded ? SetSecurityInfo(
                    raw, SE_FILE_OBJECT, DACL_SECURITY_INFORMATION | PROTECTED_DACL_SECURITY_INFORMATION, nullptr, nullptr, acl, nullptr)
              : ERROR_INVALID_SECURITY_DESCR;
  LocalFree(descriptor);
  return result == ERROR_SUCCESS ? true : Fail(result);
}

bool VerifyBroker(const HostConfig& config) {
  contracts::CallerIdentity caller;
  std::shared_ptr<void> token;
  if (!ReadToken(&caller, &token) || caller.sid != config.broker_sid || caller.sid == "S-1-5-18" || caller.sid == "S-1-5-20" ||
      caller.elevated_administrator || !contracts::IsOwnerSid(config.service_sid))
    return Fail(ERROR_ACCESS_DENIED);
  PSID service = nullptr;
  if (!ConvertStringSidToSidA(config.service_sid.c_str(), &service))
    return false;
  // CheckTokenMembership requires an impersonation token.
  HANDLE duplicate = nullptr;
  BOOL member = FALSE;
  const bool ok = DuplicateToken(token.get(), SecurityIdentification, &duplicate) && CheckTokenMembership(duplicate, service, &member);
  if (duplicate)
    CloseHandle(duplicate);
  DWORD size = 0;
  GetTokenInformation(token.get(), TokenRestrictedSids, nullptr, 0, &size);
  bool restricted = false;
  if (GetLastError() == ERROR_INSUFFICIENT_BUFFER && size <= 65536 && size >= sizeof(TOKEN_GROUPS)) {
    std::vector<BYTE> groups(size);
    if (GetTokenInformation(token.get(), TokenRestrictedSids, groups.data(), size, &size)) {
      const auto* list = reinterpret_cast<const TOKEN_GROUPS*>(groups.data());
      for (DWORD index = 0; index < list->GroupCount; ++index)
        if (EqualSid(list->Groups[index].Sid, service))
          restricted = true;
    }
  }
  LocalFree(service);
  return ok && member && restricted ? true : Fail(ERROR_ACCESS_DENIED);
}

namespace {
bool AddQueryAccess(HANDLE object, PSID sid, DWORD rights) {
  PACL previous = nullptr, candidate = nullptr;
  PSECURITY_DESCRIPTOR descriptor = nullptr;
  DWORD error = GetSecurityInfo(object, SE_KERNEL_OBJECT, DACL_SECURITY_INFORMATION, nullptr, nullptr, &previous, nullptr, &descriptor);
  if (error != ERROR_SUCCESS)
    return Fail(error);
  EXPLICIT_ACCESSW access = {};
  access.grfAccessPermissions = rights;
  access.grfAccessMode = GRANT_ACCESS;
  access.Trustee.TrusteeForm = TRUSTEE_IS_SID;
  access.Trustee.ptstrName = static_cast<LPWSTR>(sid);
  error = SetEntriesInAclW(1, &access, previous, &candidate);
  if (error == ERROR_SUCCESS)
    error = SetSecurityInfo(object, SE_KERNEL_OBJECT, DACL_SECURITY_INFORMATION, nullptr, nullptr, candidate, nullptr);
  if (candidate)
    LocalFree(candidate);
  LocalFree(descriptor);
  return error == ERROR_SUCCESS ? true : Fail(error);
}
}  // namespace

bool GrantClientQuery() {
  BYTE users[SECURITY_MAX_SID_SIZE] = {};
  DWORD size = sizeof(users);
  return CreateWellKnownSid(WinAuthenticatedUserSid, nullptr, users, &size) &&
         AddQueryAccess(GetCurrentProcess(), users, PROCESS_QUERY_LIMITED_INFORMATION | SYNCHRONIZE);
}

bool GrantBrokerQuery() {
  const auto service = AccountSid(std::wstring(L"NT SERVICE\\") + kServiceName);
  PSID sid = nullptr;
  if (!contracts::IsOwnerSid(service) || !ConvertStringSidToSidA(service.c_str(), &sid))
    return false;
  bool ok = AddQueryAccess(GetCurrentProcess(), sid, PROCESS_QUERY_LIMITED_INFORMATION | SYNCHRONIZE);
  HANDLE token = nullptr;
  if (ok) {
    ok = OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY | READ_CONTROL | WRITE_DAC, &token) != FALSE;
    if (ok)
      ok = AddQueryAccess(token, sid, TOKEN_QUERY);
  }
  if (token)
    CloseHandle(token);
  LocalFree(sid);
  return ok;
}

bool OwnerProfileReady(const std::string& owner) {
  contracts::CallerIdentity caller;
  std::shared_ptr<void> token;
  if (!ReadToken(&caller, &token) || caller.sid != owner || caller.elevated_administrator || owner == "S-1-5-18" || owner == "S-1-5-19" ||
      owner == "S-1-5-20")
    return Fail(ERROR_ACCESS_DENIED);
  HANDLE thread_token = nullptr;
  if (OpenThreadToken(GetCurrentThread(), TOKEN_QUERY, TRUE, &thread_token)) {
    CloseHandle(thread_token);
    return Fail(ERROR_BAD_IMPERSONATION_LEVEL);
  }
  if (GetLastError() != ERROR_NO_TOKEN)
    return false;
  HKEY profile = nullptr, current = nullptr;
  if (RegOpenKeyExW(HKEY_USERS, Wide(owner).c_str(), 0, KEY_READ, &profile) != ERROR_SUCCESS)
    return Fail(ERROR_NO_SUCH_LOGON_SESSION);
  RegCloseKey(profile);
  if (RegOpenCurrentUser(KEY_READ, &current) != ERROR_SUCCESS)
    return Fail(ERROR_NO_SUCH_LOGON_SESSION);
  RegCloseKey(current);
  wchar_t directory[32768] = {}, environment[32768] = {};
  DWORD size = static_cast<DWORD>(std::size(directory));
  const DWORD length = GetEnvironmentVariableW(L"USERPROFILE", environment, static_cast<DWORD>(std::size(environment)));
  return GetUserProfileDirectoryW(token.get(), directory, &size) && length && length < std::size(environment) &&
                 _wcsicmp(directory, environment) == 0 && GetFileAttributesW(directory) != INVALID_FILE_ATTRIBUTES
             ? true
             : Fail(ERROR_BAD_PROFILE);
}

bool ActiveSession(const std::string& owner, DWORD session) {
  if (!session)
    return false;
  LPWSTR buffer = nullptr;
  DWORD size = 0;
  if (!WTSQuerySessionInformationW(WTS_CURRENT_SERVER_HANDLE, session, WTSConnectState, &buffer, &size))
    return false;
  const bool active = size == sizeof(WTS_CONNECTSTATE_CLASS) && *reinterpret_cast<WTS_CONNECTSTATE_CLASS*>(buffer) == WTSActive;
  WTSFreeMemory(buffer);
  if (!active)
    return false;
  std::wstring account;
  if (!WTSQuerySessionInformationW(WTS_CURRENT_SERVER_HANDLE, session, WTSDomainName, &buffer, &size))
    return false;
  account = buffer;
  WTSFreeMemory(buffer);
  if (!account.empty())
    account += L"\\";
  if (!WTSQuerySessionInformationW(WTS_CURRENT_SERVER_HANDLE, session, WTSUserName, &buffer, &size))
    return false;
  account += buffer;
  WTSFreeMemory(buffer);
  return AccountSid(account) == owner;
}
}  // namespace service
}  // namespace backup
