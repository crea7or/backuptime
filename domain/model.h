#pragma once

#include <cstdint>
#include <map>
#include <string>
#include <vector>

#include "../contracts/ownership.h"
#include "../picojson.h"

namespace backup {
namespace domain {

// Persisted values are an ABI. Keep these independent of Windows/UI headers.
enum class Kind : int {
  invalid = 0,
  time_event = 1,
  schedule = 3,
  folder = 5,
  filter = 6,
  dynamic_folder = 7,
  copy = 0x11,
  execute = 0x14,
  sound = 0x17,
  device_event = 0x1a,
  message = 0x1d,
  system_event = 0x20,
  archive = 0x23,
  pause = 0x26,
  remove = 0x2b,
  custom_folder = 0x2e,
  power = 0x2f,
  sync = 0x32
};

enum class Group { schedules, actions, events, folders, filters };
bool IsMember(Kind kind, Group group);
bool ValidateFields(const picojson::object& fields);

// An independent, owning configuration value. It contains no observers, execution
// handles, clocks, localized names or implicit account identity. Copy/assignment
// and Clone deep-copy every nested definition. JSON child order is retained.
class Definition {
 public:

  static bool Load(const picojson::object& json, Definition* output);
  static bool LoadCollection(const picojson::array& json, Group group, std::vector<Definition>* output);
  picojson::object Save() const;

  Definition Clone() const {
    return *this;
  }

  Kind kind() const {
    return kind_;
  }

  const picojson::object& fields() const {
    return fields_;
  }

  const std::vector<Definition>& children(const std::string& slot) const;

  // Mutations validate a complete candidate and leave this value intact on error.
  bool SetField(const std::string& name, const picojson::value& value);
  bool ReplaceChildren(const std::string& slot, const std::vector<Definition>& values);

 private:

  Kind kind_ = Kind::invalid;
  picojson::object fields_;
  std::map<std::string, std::vector<Definition>> children_;
};

// Owner-bearing service definitions use an explicit envelope. Legacy desktop
// configuration remains readable, but cannot become owned through an ordinary
// load. IDs are supplied by a trusted caller, never guessed from aliases/order.
class OwnedSchedule {
 public:

  static bool Load(const picojson::object& json, OwnedSchedule* output);
  static contracts::Result ImportLegacy(const Definition& legacy,
                                        const contracts::CallerIdentity& caller,
                                        const std::string& schedule_id,
                                        const std::vector<std::string>& action_ids,
                                        const std::string& requested_owner,
                                        bool explicit_create_for_owner,
                                        OwnedSchedule* output);
  picojson::object Save() const;
  contracts::Result Update(const contracts::CallerIdentity& caller, const OwnedSchedule& submitted, uint64_t expected_revision);

  const contracts::ScheduleIdentity& identity() const {
    return identity_;
  }

  const Definition& definition() const {
    return definition_;
  }

  const std::vector<std::string>& action_ids() const {
    return action_ids_;
  }

 private:

  contracts::ScheduleIdentity identity_;
  Definition definition_;
  std::vector<std::string> action_ids_;
};

}  // namespace domain
}  // namespace backup
