#include "stdafx.h"

#include "migration.h"

#include <bcrypt.h>

#include <algorithm>
#include <iomanip>
#include <limits>
#include <set>
#include <sstream>
#include <stdexcept>

#include "../picojson_utils.h"

namespace backup {
namespace service {
namespace {
using Object = picojson::object;
using Array = picojson::array;
using Value = picojson::value;
using Kind = domain::Kind;

bool NoAuthority(const Value& value) {
  if (value.is<Object>()) {
    for (const auto& field : value.get<Object>()) {
      for (const char* forbidden : {"identity",
                                    "owner_sid",
                                    "caller_sid",
                                    "administrator",
                                    "schedule_id",
                                    "action_ids",
                                    "revision",
                                    "actor_sid",
                                    "broker_sid",
                                    "service_sid",
                                    "expected_revision",
                                    "elevated_administrator"})
        if (field.first == forbidden)
          return false;
      if (!NoAuthority(field.second))
        return false;
    }
  } else if (value.is<Array>()) {
    for (const auto& child : value.get<Array>())
      if (!NoAuthority(child))
        return false;
  }
  return true;
}

void Review(const domain::Definition& definition, std::set<std::string>* requirements) {
  switch (definition.kind()) {
    case Kind::copy:
    case Kind::sync:
    case Kind::remove:
      requirements->insert("owner_paths_filters_network_and_efs");
      break;
    case Kind::archive:
      requirements->insert("owner_paths_filters_network_and_efs");
      requirements->insert("archive_dll_and_password");
      break;
    case Kind::execute:
      requirements->insert("legacy_process_or_shell_behavior");
      break;
    case Kind::message:
    case Kind::sound:
      requirements->insert("owner_session_agent");
      break;
    case Kind::power:
      requirements->insert("administrative_power_grant");
      break;
    case Kind::custom_folder:
    case Kind::dynamic_folder:
      requirements->insert("owner_profile_hkcu_and_environment");
      break;
    default:
      break;
  }
  for (const char* slot : {"actions", "events", "source_folders", "destination_folders", "filters"})
    for (const auto& child : definition.children(slot))
      Review(child, requirements);
}
}  // namespace

bool MigrationOwner(const std::string& sid) {
  return contracts::IsOwnerSid(sid) && sid != "S-1-5-18" && sid != "S-1-5-19" && sid != "S-1-5-20" && sid.rfind("S-1-5-80-", 0) != 0 &&
         sid.rfind("S-1-5-32-", 0) != 0;
}

bool IsSha256(const std::string& digest) {
  return digest.size() == 64 && std::all_of(digest.begin(), digest.end(), [](char character) {
           return (character >= '0' && character <= '9') || (character >= 'a' && character <= 'f');
         });
}

std::string Sha256(const std::string& bytes) {
  if (bytes.size() > (std::numeric_limits<ULONG>::max)())
    throw std::invalid_argument("hash input size");
  unsigned char digest[32] = {};
  const auto status = BCryptHash(BCRYPT_SHA256_ALG_HANDLE,
                                 nullptr,
                                 0,
                                 reinterpret_cast<PUCHAR>(const_cast<char*>(bytes.data())),
                                 static_cast<ULONG>(bytes.size()),
                                 digest,
                                 sizeof(digest));
  if (status < 0)
    throw std::runtime_error("sha256");
  constexpr char hex[] = "0123456789abcdef";
  std::string output;
  output.reserve(64);
  for (const auto byte : digest) {
    output.push_back(hex[byte >> 4]);
    output.push_back(hex[byte & 15]);
  }
  return output;
}

bool ParseLegacy(const Object& json, LegacyConfiguration* output) {
  if (!output || json.size() != 1 || !json.count("schedules") || !json.at("schedules").is<Array>() || !NoAuthority(Value(json)))
    return false;
  const auto& values = json.at("schedules").get<Array>();
  LegacyConfiguration candidate;
  if (values.size() > kMaximumLegacySchedules ||
      !domain::Definition::LoadCollection(values, domain::Group::schedules, &candidate.schedules))
    return false;
  std::set<std::string> requirements{"owner_enrollment_and_explicit_enable"};
  for (const auto& schedule : candidate.schedules)
    Review(schedule, &requirements);
  candidate.review.assign(requirements.begin(), requirements.end());
  *output = std::move(candidate);
  return true;
}

bool ParseLegacy(const std::string& bytes, LegacyConfiguration* output) {
  Value value;
  return contracts::ParseDocumentJson(bytes, &value) && value.is<Object>() && ParseLegacy(value.get<Object>(), output);
}

contracts::Status AppendLegacy(const contracts::CallerIdentity& caller,
                               const std::string& owner,
                               bool confirmed,
                               const LegacyConfiguration& legacy,
                               CoordinatorState* candidate,
                               Array* ids) {
  using Status = contracts::Status;
  if (!candidate || !ids || !MigrationOwner(caller.sid) || !MigrationOwner(owner))
    return Status::invalid;
  const bool foreign = owner != caller.sid;
  if (foreign && (!caller.elevated_administrator || !confirmed))
    return Status::not_found;
  if (legacy.schedules.size() > kMaximumLegacySchedules || candidate->schedules.size() > kMaximumSchedules ||
      legacy.schedules.size() > kMaximumSchedules - candidate->schedules.size())
    return Status::busy;
  auto next = *candidate;
  Array imported;
  // Keep a legacy collection's display/export order in the ID-ordered store.
  // The fresh batch prefix supplies identity; the suffix is only its ordinal.
  const auto prefix = NewId().substr(0, 24);
  for (const auto& definition : legacy.schedules) {
    if (definition.kind() != Kind::schedule || !NoAuthority(Value(definition.Save())))
      return Status::invalid;
    std::vector<std::string> actions;
    for (size_t index = 0; index < definition.children("actions").size(); ++index)
      actions.push_back(NewId());
    domain::OwnedSchedule owned;
    std::ostringstream identifier;
    identifier << prefix << std::hex << std::setfill('0') << std::setw(12) << imported.size();
    const auto id = identifier.str();
    if (domain::OwnedSchedule::ImportLegacy(definition, caller, id, actions, owner, foreign, &owned) != contracts::Result::ok)
      return Status::invalid;
    ScheduleState state;
    state.schedule = std::move(owned);
    for (const auto& event : definition.children("events")) {
      const auto minute = picojson::getInt64(event.fields(), "last_activation_time", 0);
      state.event_minutes.push_back(minute > 0 ? minute : -1);
    }
    if (!next.schedules.emplace(id, std::move(state)).second)
      return Status::conflict;
    imported.emplace_back(id);
  }
  *candidate = std::move(next);
  *ids = std::move(imported);
  return Status::ok;
}

Object ExportLegacy(const contracts::CallerIdentity& caller,
                    const std::string& owner,
                    const std::vector<domain::OwnedSchedule>& schedules) {
  if (!MigrationOwner(caller.sid) || !MigrationOwner(owner) || (caller.sid != owner && !caller.elevated_administrator))
    throw std::invalid_argument("export owner");
  Array definitions;
  for (const auto& schedule : schedules) {
    if (schedule.identity().owner_sid != owner ||
        !contracts::CanAccess(caller, schedule.identity(), contracts::Operation::export_configuration))
      throw std::invalid_argument("mixed export owners");
    definitions.emplace_back(schedule.definition().Save());
  }
  return {{"schedules", Value(definitions)}};
}
}  // namespace service
}  // namespace backup
