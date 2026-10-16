#include "stdafx.h"

#include "deployment_state.h"

#include "../contracts/build_identity.h"
#include "migration_files.h"

namespace backup {
namespace service {
bool ActiveDeployment(const std::string& bytes) {
  picojson::value value;
  if (!contracts::ParseJson(bytes, &value) || !value.is<picojson::object>())
    return false;
  const auto& object = value.get<picojson::object>();
  if (object.size() != 6)
    return false;
  const auto text = [&](const char* key) {
    const auto found = object.find(key);
    return found != object.end() && found->second.is<std::string>() ? found->second.get<std::string>() : std::string();
  };
  const auto number = [&](const char* key) {
    const auto found = object.find(key);
    return found != object.end() && found->second.is<int64_t>() ? found->second.get<int64_t>() : int64_t{-1};
  };
  return number("schema_version") == 1 && number("protocol_version") == contracts::kProtocolVersion && text("status") == "active" &&
         text("build") == contracts::BuildIdentity() && contracts::IsStableId(text("deployment_id")) && IsSha256(text("package_sha256"));
}

bool VerifyDeployment(const HostConfig& config, ProtectedPaths* pins) {
  const auto directory = config.root + L"\\deployment", path = directory + L"\\current.json";
  const std::set<std::string> writers{"S-1-5-18", "S-1-5-32-544", config.service_sid};
  if (!pins) {
    SetLastError(ERROR_INVALID_PARAMETER);
    return false;
  }
  if (!pins->Pin(directory, true, writers) || !pins->Pin(path, false, writers))
    return false;
  file_ops::ResetFailureDiagnostic();
  try {
    if (ActiveDeployment(ReadMigrationFile(path)))
      return true;
  } catch (...) {
    const auto diagnostic = file_ops::GetFailureDiagnostic();
    SetLastError(diagnostic.error ? diagnostic.error : ERROR_INVALID_DATA);
    return false;
  }
  SetLastError(ERROR_REVISION_MISMATCH);
  return false;
}
}  // namespace service
}  // namespace backup
