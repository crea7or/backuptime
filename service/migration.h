#pragma once

#include "coordinator_state.h"

namespace backup {
namespace service {
inline constexpr size_t kMaximumLegacySchedules = 1024;

struct LegacyConfiguration {
  std::vector<domain::Definition> schedules;
  std::vector<std::string> review;
};

// Strict ownership-free legacy input. No authority comes from JSON or a path.
bool ParseLegacy(const picojson::object& json, LegacyConfiguration* output);
bool ParseLegacy(const std::string& bytes, LegacyConfiguration* output);
bool MigrationOwner(const std::string& sid);
bool IsSha256(const std::string& digest);
std::string Sha256(const std::string& bytes);

// Prepare all records before publishing any. The caller supplies trusted actor
// identity and explicit target owner. The source hash is evidence, not authority.
contracts::Status AppendLegacy(const contracts::CallerIdentity& caller,
                               const std::string& owner,
                               bool confirmed,
                               const LegacyConfiguration& legacy,
                               CoordinatorState* candidate,
                               picojson::array* ids);
picojson::object ExportLegacy(const contracts::CallerIdentity& caller,
                              const std::string& owner,
                              const std::vector<domain::OwnedSchedule>& schedules);
}  // namespace service
}  // namespace backup
