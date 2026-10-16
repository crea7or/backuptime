#include "stdafx.h"

#include "windows_identity.h"

#include <objbase.h>
#include <sddl.h>

#include <exception>
#include <memory>

namespace backup {
namespace service {
namespace {
using Handle = std::unique_ptr<void, decltype(&CloseHandle)>;
using LocalMemory = std::unique_ptr<void, decltype(&LocalFree)>;

bool Fail(DWORD value, DWORD* error) {
  if (error)
    *error = value;
  return false;
}

class Impersonation {
 public:

  Impersonation() = default;
  Impersonation(const Impersonation&) = delete;
  Impersonation& operator=(const Impersonation&) = delete;

  ~Impersonation() {
    Revert();
  }

  void Revert() {
    if (active_) {
      if (!RevertToSelf()) {
        // Continuing a privileged server thread under an unexpected identity is
        // unsafe. Do not return to a request loop after failed restoration.
        RaiseFailFastException(nullptr, nullptr, 0);
        std::terminate();
      }
      active_ = false;
    }
  }

 private:

  bool active_ = true;
};
}  // namespace

bool ReadTokenIdentity(HANDLE token, contracts::CallerIdentity* output, DWORD* error) {
  if (!output || !token || token == INVALID_HANDLE_VALUE)
    return Fail(ERROR_INVALID_PARAMETER, error);
  TOKEN_TYPE type = TokenPrimary;
  DWORD size = 0;
  if (!GetTokenInformation(token, TokenType, &type, sizeof(type), &size))
    return Fail(GetLastError(), error);
  if (type == TokenImpersonation) {
    SECURITY_IMPERSONATION_LEVEL level = SecurityAnonymous;
    if (!GetTokenInformation(token, TokenImpersonationLevel, &level, sizeof(level), &size))
      return Fail(GetLastError(), error);
    if (level < SecurityIdentification)
      return Fail(ERROR_BAD_IMPERSONATION_LEVEL, error);
  }
  size = 0;
  const BOOL sized = GetTokenInformation(token, TokenUser, nullptr, 0, &size);
  const DWORD sizing_error = sized ? ERROR_SUCCESS : GetLastError();
  if (!sized && sizing_error != ERROR_INSUFFICIENT_BUFFER)
    return Fail(sizing_error, error);
  if (sized || size < sizeof(TOKEN_USER) || size > 65536)
    return Fail(ERROR_INVALID_DATA, error);
  std::vector<BYTE> user_data(size);
  if (!GetTokenInformation(token, TokenUser, user_data.data(), size, &size))
    return Fail(GetLastError(), error);
  const auto* user = reinterpret_cast<const TOKEN_USER*>(user_data.data());
  if (!IsValidSid(user->User.Sid))
    return Fail(ERROR_INVALID_SID, error);
  LPSTR text = nullptr;
  if (!ConvertSidToStringSidA(user->User.Sid, &text))
    return Fail(GetLastError(), error);
  LocalMemory text_owner(text, LocalFree);
  contracts::CallerIdentity candidate;
  candidate.sid = text;
  if (!contracts::IsOwnerSid(candidate.sid))
    return Fail(ERROR_INVALID_SID, error);

  TOKEN_ELEVATION elevation = {};
  if (!GetTokenInformation(token, TokenElevation, &elevation, sizeof(elevation), &size))
    return Fail(GetLastError(), error);
  BYTE admin[SECURITY_MAX_SID_SIZE] = {};
  DWORD admin_size = sizeof(admin);
  if (!CreateWellKnownSid(WinBuiltinAdministratorsSid, nullptr, admin, &admin_size))
    return Fail(GetLastError(), error);
  size = 0;
  GetTokenInformation(token, TokenGroups, nullptr, 0, &size);
  if (GetLastError() != ERROR_INSUFFICIENT_BUFFER || size < sizeof(TOKEN_GROUPS) || size > 65536)
    return Fail(ERROR_INVALID_DATA, error);
  std::vector<BYTE> group_data(size);
  if (!GetTokenInformation(token, TokenGroups, group_data.data(), size, &size))
    return Fail(GetLastError(), error);
  const auto* groups = reinterpret_cast<const TOKEN_GROUPS*>(group_data.data());
  BOOL member = FALSE;
  for (DWORD index = 0; index < groups->GroupCount; ++index)
    if (EqualSid(groups->Groups[index].Sid, admin) && (groups->Groups[index].Attributes & SE_GROUP_ENABLED) &&
        !(groups->Groups[index].Attributes & SE_GROUP_USE_FOR_DENY_ONLY))
      member = TRUE;
  candidate.elevated_administrator = elevation.TokenIsElevated != 0 && member != FALSE && !IsTokenRestricted(token);
  *output = std::move(candidate);
  if (error)
    *error = ERROR_SUCCESS;
  return true;
}

bool ReadPipeIdentity(HANDLE pipe, contracts::CallerIdentity* output, DWORD* error) {
  if (!output || !pipe || pipe == INVALID_HANDLE_VALUE)
    return Fail(ERROR_INVALID_PARAMETER, error);
  HANDLE previous = nullptr;
  if (OpenThreadToken(GetCurrentThread(), TOKEN_QUERY, TRUE, &previous)) {
    Handle previous_owner(previous, CloseHandle);
    return Fail(ERROR_BAD_IMPERSONATION_LEVEL, error);
  }
  if (GetLastError() != ERROR_NO_TOKEN)
    return Fail(GetLastError(), error);
  if (!ImpersonateNamedPipeClient(pipe))
    return Fail(GetLastError(), error);
  Impersonation impersonation;
  HANDLE token = nullptr;
  if (!OpenThreadToken(GetCurrentThread(), TOKEN_QUERY, TRUE, &token))
    return Fail(GetLastError(), error);
  Handle token_owner(token, CloseHandle);
  contracts::CallerIdentity candidate;
  if (!ReadTokenIdentity(token, &candidate, error))
    return false;
  impersonation.Revert();
  *output = std::move(candidate);
  if (error)
    *error = ERROR_SUCCESS;
  return true;
}

bool BuildPipeSecurity(const std::string& broker_sid, const std::string& client_sid, std::vector<BYTE>* output, DWORD* error) {
  if (!output || !contracts::IsOwnerSid(broker_sid) || !contracts::IsOwnerSid(client_sid) || broker_sid == client_sid)
    return Fail(ERROR_INVALID_PARAMETER, error);
  // Specific client rights exclude FILE_APPEND_DATA/FILE_CREATE_PIPE_INSTANCE.
  const std::string sddl = "D:P(A;;FA;;;SY)(A;;FA;;;BA)(A;;FA;;;" + broker_sid + ")(A;;0x00100183;;;" + client_sid + ")";
  PSECURITY_DESCRIPTOR descriptor = nullptr;
  if (!ConvertStringSecurityDescriptorToSecurityDescriptorA(sddl.c_str(), SDDL_REVISION_1, &descriptor, nullptr))
    return Fail(GetLastError(), error);
  LocalMemory owner(descriptor, LocalFree);
  const auto size = GetSecurityDescriptorLength(descriptor);
  const auto* bytes = static_cast<const BYTE*>(descriptor);
  std::vector<BYTE> candidate(bytes, bytes + size);
  *output = std::move(candidate);
  if (error)
    *error = ERROR_SUCCESS;
  return true;
}

bool NewStableId(std::string* output, DWORD* error) {
  if (!output)
    return Fail(ERROR_INVALID_PARAMETER, error);
  GUID id = {};
  const HRESULT result = CoCreateGuid(&id);
  if (FAILED(result))
    return Fail(static_cast<DWORD>(result), error);
  wchar_t text[40] = {};
  if (!StringFromGUID2(id, text, _countof(text)))
    return Fail(ERROR_INVALID_DATA, error);
  std::string candidate;
  for (size_t index = 1; text[index] && text[index] != L'}'; ++index) {
    auto character = static_cast<char>(text[index]);
    if (character >= 'A' && character <= 'F')
      character = static_cast<char>(character + ('a' - 'A'));
    candidate.push_back(character);
  }
  if (!contracts::IsStableId(candidate))
    return Fail(ERROR_INVALID_DATA, error);
  *output = std::move(candidate);
  if (error)
    *error = ERROR_SUCCESS;
  return true;
}
}  // namespace service
}  // namespace backup
