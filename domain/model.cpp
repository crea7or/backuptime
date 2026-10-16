#include "stdafx.h"

#include "model.h"

#include <algorithm>
#include <set>
#include <utility>

namespace backup {
namespace domain {
namespace {
using Slot = std::pair<const char*, Group>;

std::vector<Slot> Slots(Kind kind) {
  if (kind == Kind::schedule)
    return {{"actions", Group::actions}, {"events", Group::events}};
  if (kind == Kind::copy || kind == Kind::sync || kind == Kind::archive)
    return {{"source_folders", Group::folders}, {"destination_folders", Group::folders}};
  if (kind == Kind::remove)
    return {{"source_folders", Group::folders}};
  if (IsMember(kind, Group::folders))
    return {{"filters", Group::filters}};
  return {};
}

int64_t Integer(const picojson::object& object, const char* key, int64_t fallback = 0) {
  const auto found = object.find(key);
  return found == object.end() ? fallback : found->second.get<int64_t>();
}

bool ValidOptions(Kind kind, const picojson::object& object) {
  if (kind == Kind::time_event) {
    const auto period = Integer(object, "periodicity_selected");
    const auto count = Integer(object, "periodicity_value");
    if (Integer(object, "event_activation_time", -1) < 0 || (period != 0 && count == 0) || (period > 0 && period <= 2 && count != 1))
      return false;
  }
  if (kind == Kind::copy || kind == Kind::sync || kind == Kind::archive) {
    // Historical unset FILETIME values 0 and 1 both mean no completed backup.
    const auto last = Integer(object, "time_of_last_backup");
    const auto full = Integer(object, "time_of_last_full_backup");
    if ((full <= 1 ? 0 : full) > (last <= 1 ? 0 : last))
      return false;
  }
  return true;
}

bool ValidActionIds(const Definition& definition, const contracts::ScheduleIdentity& identity, const std::vector<std::string>& ids) {
  if (definition.kind() != Kind::schedule || !contracts::IsValid(identity) || ids.size() != definition.children("actions").size())
    return false;
  std::set<std::string> unique{identity.schedule_id};
  for (const auto& id : ids) {
    if (!contracts::IsStableId(id) || !unique.insert(id).second)
      return false;
  }
  return true;
}
}  // namespace

bool IsMember(Kind kind, Group group) {
  switch (group) {
    case Group::schedules:
      return kind == Kind::schedule;
    case Group::actions:
      return kind == Kind::copy || kind == Kind::execute || kind == Kind::sound || kind == Kind::message || kind == Kind::archive ||
             kind == Kind::pause || kind == Kind::remove || kind == Kind::power || kind == Kind::sync;
    case Group::events:
      return kind == Kind::time_event || kind == Kind::device_event || kind == Kind::system_event;
    case Group::folders:
      return kind == Kind::folder || kind == Kind::dynamic_folder || kind == Kind::custom_folder;
    case Group::filters:
      return kind == Kind::filter;
  }
  return false;
}

bool Definition::Load(const picojson::object& json, Definition* output) {
  if (!output || !ValidateFields(json))
    return false;
  const auto type = json.find("type");
  if (type == json.end() || type->second.get<int64_t>() > INT32_MAX)
    return false;
  Definition candidate;
  candidate.kind_ = static_cast<Kind>(type->second.get<int64_t>());
  bool known = false;
  for (auto group : {Group::schedules, Group::actions, Group::events, Group::folders, Group::filters})
    known = known || IsMember(candidate.kind_, group);
  if (!known || !ValidOptions(candidate.kind_, json))
    return false;
  const auto slots = Slots(candidate.kind_);
  // Inspect shape before copying. Copying an unchecked picojson subtree would
  // recurse through it even when its child type will subsequently be rejected.
  for (const auto& field : json) {
    if (std::any_of(slots.begin(), slots.end(), [&field](const Slot& slot) {
          return field.first == slot.first;
        }))
      continue;
    if (field.second.is<picojson::object>() || field.second.is<picojson::array>())
      return false;
    candidate.fields_.emplace(field.first, field.second);
  }
  for (const auto& slot : slots) {
    const auto found = json.find(slot.first);
    if (found == json.end() || !found->second.is<picojson::array>() ||
        !LoadCollection(found->second.get<picojson::array>(), slot.second, &candidate.children_[slot.first]))
      return false;
  }
  for (const char* reserved :
       {"identity", "owner_sid", "schedule_id", "action_id", "action_ids", "revision", "schema_version", "is_admin", "caller_sid"}) {
    if (candidate.fields_.count(reserved))
      return false;
  }
  if (candidate.kind_ == Kind::sync &&
      (candidate.children("source_folders").size() != 1 || candidate.children("destination_folders").size() != 1))
    return false;
  *output = std::move(candidate);
  return true;
}

bool Definition::LoadCollection(const picojson::array& json, Group group, std::vector<Definition>* output) {
  if (!output)
    return false;
  switch (group) {
    case Group::schedules:
    case Group::actions:
    case Group::events:
    case Group::folders:
    case Group::filters:
      break;
    default:
      return false;
  }
  std::vector<Definition> candidate;
  candidate.reserve(json.size());
  for (const auto& item : json) {
    Definition definition;
    if (!item.is<picojson::object>())
      return false;
    const auto& object = item.get<picojson::object>();
    const auto type = object.find("type");
    // Check membership before descending: even a hostile recursive schedule tree
    // cannot grow beyond schedule -> action -> folder -> filter.
    if (type == object.end() || !type->second.is<int64_t>() || type->second.get<int64_t>() < 0 || type->second.get<int64_t>() > INT32_MAX ||
        !IsMember(static_cast<Kind>(type->second.get<int64_t>()), group) || !Load(object, &definition))
      return false;
    candidate.push_back(std::move(definition));
  }
  *output = std::move(candidate);
  return true;
}

picojson::object Definition::Save() const {
  picojson::object result = fields_;
  for (const auto& slot : children_) {
    picojson::array values;
    for (const auto& child : slot.second)
      values.emplace_back(child.Save());
    result[slot.first] = picojson::value(values);
  }
  return result;
}

const std::vector<Definition>& Definition::children(const std::string& slot) const {
  static const std::vector<Definition> empty;
  const auto found = children_.find(slot);
  return found == children_.end() ? empty : found->second;
}

bool Definition::SetField(const std::string& name, const picojson::value& value) {
  if (name == "type")
    return false;
  for (const auto& slot : Slots(kind_))
    if (name == slot.first)
      return false;
  auto json = Save();
  json[name] = value;
  return Load(json, this);
}

bool Definition::ReplaceChildren(const std::string& slot, const std::vector<Definition>& values) {
  const auto slots = Slots(kind_);
  if (std::none_of(slots.begin(), slots.end(), [&slot](const Slot& value) {
        return value.first == slot;
      }))
    return false;
  auto json = Save();
  picojson::array children;
  for (const auto& value : values)
    children.emplace_back(value.Save());
  json[slot] = picojson::value(children);
  return Load(json, this);
}

contracts::Result OwnedSchedule::ImportLegacy(const Definition& legacy,
                                              const contracts::CallerIdentity& caller,
                                              const std::string& schedule_id,
                                              const std::vector<std::string>& action_ids,
                                              const std::string& requested_owner,
                                              bool explicit_create_for_owner,
                                              OwnedSchedule* output) {
  if (!output)
    return contracts::Result::invalid;
  OwnedSchedule candidate;
  auto result = contracts::CreateIdentity(caller, schedule_id, requested_owner, explicit_create_for_owner, &candidate.identity_);
  if (result != contracts::Result::ok)
    return result;
  if (!ValidActionIds(legacy, candidate.identity_, action_ids))
    return contracts::Result::invalid;
  candidate.definition_ = legacy;
  // Enrollment/migration review in later phases must explicitly enable execution.
  if (!candidate.definition_.SetField("active", picojson::value(false)))
    return contracts::Result::invalid;
  candidate.action_ids_ = action_ids;
  *output = std::move(candidate);
  return contracts::Result::ok;
}

bool OwnedSchedule::Load(const picojson::object& json, OwnedSchedule* output) {
  if (!output || json.size() != 4)
    return false;
  for (const char* name : {"schema_version", "identity", "definition", "action_ids"})
    if (json.count(name) != 1)
      return false;
  if (!json.at("schema_version").is<int64_t>() || json.at("schema_version").get<int64_t>() != 1 ||
      !json.at("definition").is<picojson::object>() || !json.at("action_ids").is<picojson::array>())
    return false;
  OwnedSchedule candidate;
  if (!contracts::LoadIdentity(json.at("identity"), &candidate.identity_) ||
      !Definition::Load(json.at("definition").get<picojson::object>(), &candidate.definition_))
    return false;
  for (const auto& value : json.at("action_ids").get<picojson::array>()) {
    if (!value.is<std::string>())
      return false;
    candidate.action_ids_.push_back(value.get<std::string>());
  }
  if (!ValidActionIds(candidate.definition_, candidate.identity_, candidate.action_ids_))
    return false;
  *output = std::move(candidate);
  return true;
}

picojson::object OwnedSchedule::Save() const {
  picojson::value identity;
  if (!ValidActionIds(definition_, identity_, action_ids_) || !contracts::SaveIdentity(identity_, &identity))
    return {};
  picojson::array ids;
  for (const auto& id : action_ids_)
    ids.emplace_back(id);
  return {{"schema_version", picojson::value(int64_t{1})},
          {"identity", identity},
          {"definition", picojson::value(definition_.Save())},
          {"action_ids", picojson::value(ids)}};
}

contracts::Result OwnedSchedule::Update(const contracts::CallerIdentity& caller,
                                        const OwnedSchedule& submitted,
                                        uint64_t expected_revision) {
  contracts::ScheduleIdentity identity;
  const auto result = contracts::PrepareUpdate(caller, identity_, submitted.identity_, expected_revision, &identity);
  if (result != contracts::Result::ok)
    return result;
  if (!ValidActionIds(submitted.definition_, submitted.identity_, submitted.action_ids_))
    return contracts::Result::invalid;
  OwnedSchedule candidate = submitted;
  candidate.identity_ = std::move(identity);
  *this = std::move(candidate);
  return contracts::Result::ok;
}

}  // namespace domain
}  // namespace backup
