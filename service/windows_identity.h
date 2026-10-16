#pragma once

#include <windows.h>

#include <string>
#include <vector>

#include "../contracts/ownership.h"

namespace backup {
namespace service {

// Explicit token handle only: an invalid client must never become the broker.
bool ReadTokenIdentity(HANDLE token, contracts::CallerIdentity* output, DWORD* error);
// Call after reading a client message. Reject nested impersonation. Revert before
// publishing the result; an unrecoverable RevertToSelf failure terminates safely.
bool ReadPipeIdentity(HANDLE pipe, contracts::CallerIdentity* output, DWORD* error);
bool BuildPipeSecurity(const std::string& broker_sid, const std::string& client_sid, std::vector<BYTE>* output, DWORD* error);
bool NewStableId(std::string* output, DWORD* error);

}  // namespace service
}  // namespace backup
