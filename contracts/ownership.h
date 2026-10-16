#pragma once

#include <cstdint>
#include <string>

#include "../picojson.h"

namespace backup {
namespace contracts {

// Trusted server-side input, never a wire DTO. Populate from a Windows token.
struct CallerIdentity {
  std::string sid;
  bool elevated_administrator = false;
};

struct ScheduleIdentity {
  std::string schedule_id;
  std::string owner_sid;
  std::uint64_t revision = 1;
};

enum class Operation { read, update, remove, run, cancel, history, logs, subscribe, export_configuration };
enum class Result { ok, invalid, not_found, conflict, ownership_change, revision_exhausted };

bool IsOwnerSid(const std::string& sid);
bool IsStableId(const std::string& id);
bool IsValid(const ScheduleIdentity& identity);
bool CanAccess(const CallerIdentity& caller, const ScheduleIdentity& identity, Operation operation);

Result CreateIdentity(const CallerIdentity& caller,
                      const std::string& generated_id,
                      const std::string& requested_owner,
                      bool create_for_owner,
                      ScheduleIdentity* output);
Result PrepareUpdate(const CallerIdentity& caller,
                     const ScheduleIdentity& stored,
                     const ScheduleIdentity& submitted,
                     std::uint64_t expected_revision,
                     ScheduleIdentity* output);

bool SaveIdentity(const ScheduleIdentity& identity, picojson::value* output);
bool LoadIdentity(const picojson::value& input, ScheduleIdentity* output);

enum class LogonMode { password, s4u, interactive };
enum class Readiness {
  ready,
  invalid,
  unvalidated_task,
  identity_mismatch,
  missing_credentials,
  missing_batch_right,
  requires_sign_in,
  interactive_only,
  restricted_logon
};

// These facts must come from enrollment/worker adapters, not a UI assertion.
struct Enrollment {
  std::string owner_sid;
  std::string worker_sid;
  LogonMode logon = LogonMode::interactive;
  bool task_validated = false;
  bool credentials_available = false;
  bool batch_logon_right = false;
};

Readiness CheckEnrollment(const Enrollment& enrollment, bool signed_in, bool unattended, bool network, bool encrypted_files);

}  // namespace contracts
}  // namespace backup
