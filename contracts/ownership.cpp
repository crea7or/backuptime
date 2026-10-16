#include "stdafx.h"

#include "ownership.h"

#include <limits>

namespace backup {
namespace contracts {
namespace {
constexpr std::uint64_t kMaximumRevision = static_cast<std::uint64_t>((std::numeric_limits<std::int64_t>::max)());

bool ReadDecimal(const std::string& text, size_t* offset, std::uint64_t maximum) {
  const auto start = *offset;
  std::uint64_t value = 0;
  while (*offset < text.size() && text[*offset] >= '0' && text[*offset] <= '9') {
    const auto digit = static_cast<unsigned int>(text[*offset] - '0');
    if (value > maximum / 10 || (value == maximum / 10 && digit > maximum % 10))
      return false;
    value = value * 10 + digit;
    ++*offset;
  }
  return *offset > start && (*offset == start + 1 || text[start] != '0');
}

const picojson::value* Field(const picojson::object& object, const char* key) {
  const auto found = object.find(key);
  return found == object.end() ? nullptr : &found->second;
}
}  // namespace

bool IsOwnerSid(const std::string& sid) {
  if (sid.size() > 184 || sid.compare(0, 4, "S-1-") != 0)
    return false;
  size_t offset = 4;
  if (!ReadDecimal(sid, &offset, 0xFFFFFFFFFFFFULL))
    return false;
  unsigned int count = 0;
  while (offset < sid.size()) {
    if (sid[offset++] != '-' || ++count > 15 || !ReadDecimal(sid, &offset, 0xFFFFFFFFULL))
      return false;
  }
  return count > 0;
}

bool IsStableId(const std::string& id) {
  if (id.size() != 36)
    return false;
  bool nonzero = false;
  for (size_t index = 0; index < id.size(); ++index) {
    const auto character = id[index];
    if (index == 8 || index == 13 || index == 18 || index == 23) {
      if (character != '-')
        return false;
    } else {
      if (!((character >= '0' && character <= '9') || (character >= 'a' && character <= 'f')))
        return false;
      nonzero = nonzero || character != '0';
    }
  }
  return nonzero;
}

bool IsValid(const ScheduleIdentity& identity) {
  return IsStableId(identity.schedule_id) && IsOwnerSid(identity.owner_sid) && identity.revision > 0 &&
         identity.revision <= kMaximumRevision;
}

bool CanAccess(const CallerIdentity& caller, const ScheduleIdentity& identity, Operation operation) {
  if (!IsOwnerSid(caller.sid) || !IsValid(identity))
    return false;
  switch (operation) {
    case Operation::read:
    case Operation::update:
    case Operation::remove:
    case Operation::run:
    case Operation::cancel:
    case Operation::history:
    case Operation::logs:
    case Operation::subscribe:
    case Operation::export_configuration:
      return caller.elevated_administrator || caller.sid == identity.owner_sid;
  }
  return false;
}

Result CreateIdentity(const CallerIdentity& caller,
                      const std::string& generated_id,
                      const std::string& requested_owner,
                      bool create_for_owner,
                      ScheduleIdentity* output) {
  if (!output || !IsOwnerSid(caller.sid) || !IsStableId(generated_id))
    return Result::invalid;
  if (create_for_owner && !caller.elevated_administrator)
    return Result::not_found;
  const auto owner = create_for_owner ? requested_owner : caller.sid;
  if (!IsOwnerSid(owner))
    return Result::invalid;
  if (!create_for_owner && !requested_owner.empty() && requested_owner != caller.sid)
    return Result::ownership_change;
  *output = ScheduleIdentity{generated_id, owner, 1};
  return Result::ok;
}

Result PrepareUpdate(const CallerIdentity& caller,
                     const ScheduleIdentity& stored,
                     const ScheduleIdentity& submitted,
                     std::uint64_t expected_revision,
                     ScheduleIdentity* output) {
  if (!CanAccess(caller, stored, Operation::update))
    return Result::not_found;
  if (!output || !IsValid(submitted))
    return Result::invalid;
  if (submitted.schedule_id != stored.schedule_id || submitted.owner_sid != stored.owner_sid)
    return Result::ownership_change;
  if (expected_revision != stored.revision || submitted.revision != expected_revision)
    return Result::conflict;
  if (stored.revision == kMaximumRevision)
    return Result::revision_exhausted;
  auto next = stored;
  ++next.revision;
  *output = std::move(next);
  return Result::ok;
}

bool SaveIdentity(const ScheduleIdentity& identity, picojson::value* output) {
  if (!output || !IsValid(identity))
    return false;
  picojson::object object;
  object["schedule_id"] = picojson::value(identity.schedule_id);
  object["owner_sid"] = picojson::value(identity.owner_sid);
  object["revision"] = picojson::value(static_cast<int64_t>(identity.revision));
  *output = picojson::value(object);
  return true;
}

bool LoadIdentity(const picojson::value& input, ScheduleIdentity* output) {
  if (!output || !input.is<picojson::object>())
    return false;
  const auto& object = input.get<picojson::object>();
  const auto* id = Field(object, "schedule_id");
  const auto* owner = Field(object, "owner_sid");
  const auto* revision = Field(object, "revision");
  if (object.size() != 3 || !id || !id->is<std::string>() || !owner || !owner->is<std::string>() || !revision || !revision->is<int64_t>() ||
      revision->get<int64_t>() <= 0)
    return false;
  ScheduleIdentity candidate{id->get<std::string>(), owner->get<std::string>(), static_cast<std::uint64_t>(revision->get<int64_t>())};
  if (!IsValid(candidate))
    return false;
  *output = std::move(candidate);
  return true;
}

Readiness CheckEnrollment(const Enrollment& enrollment, bool signed_in, bool unattended, bool network, bool encrypted_files) {
  if (!IsOwnerSid(enrollment.owner_sid) || !IsOwnerSid(enrollment.worker_sid))
    return Readiness::invalid;
  if (!enrollment.task_validated)
    return Readiness::unvalidated_task;
  if (enrollment.owner_sid != enrollment.worker_sid)
    return Readiness::identity_mismatch;
  switch (enrollment.logon) {
    case LogonMode::password:
      if (!enrollment.credentials_available)
        return Readiness::missing_credentials;
      return enrollment.batch_logon_right ? Readiness::ready : Readiness::missing_batch_right;
    case LogonMode::s4u:
      if (network || encrypted_files)
        return Readiness::restricted_logon;
      return enrollment.batch_logon_right ? Readiness::ready : Readiness::missing_batch_right;
    case LogonMode::interactive:
      if (unattended)
        return Readiness::interactive_only;
      return signed_in ? Readiness::ready : Readiness::requires_sign_in;
  }
  return Readiness::invalid;
}
}  // namespace contracts
}  // namespace backup
