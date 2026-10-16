#include "stdafx.h"

#include <fstream>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>

#include "../../domain/model.h"

namespace {
using backup::contracts::CallerIdentity;
using backup::contracts::Result;
using backup::domain::Definition;
using backup::domain::Group;
using backup::domain::Kind;
using backup::domain::OwnedSchedule;
size_t checks = 0;

void Require(bool value, const char* message) {
  ++checks;
  if (!value)
    throw std::runtime_error(message);
}

std::string Bytes(const picojson::object& object) {
  return picojson::value(object).serialize();
}

std::string Id(size_t value) {
  std::ostringstream text;
  text << "12345678-1234-1234-1234-" << std::setw(12) << std::setfill('0') << value;
  return text.str();
}

Definition Fixture(const char* path) {
  std::ifstream file(path, std::ios::binary);
  Require(file.is_open(), "open independently authored fixture");
  const std::string text((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
  picojson::value value;
  Require(picojson::parse(value, text).empty() && value.is<picojson::object>(), "parse fixture");
  const auto& array = value.get<picojson::object>().at("schedules").get<picojson::array>();
  std::vector<Definition> definitions;
  Require(Definition::LoadCollection(array, Group::schedules, &definitions) && definitions.size() == 1, "load legacy schedule");
  Require(Bytes(definitions[0].Save()) == array[0].serialize(), "exact JSON fields and child order retained");
  return definitions[0];
}

void ModelTests(const Definition& schedule) {
  const auto original = Bytes(schedule.Save());
  Require(schedule.children("actions").size() == 9 && schedule.children("events").size() == 3, "factory catalog sizes");
  const Kind kinds[] = {
      Kind::copy, Kind::execute, Kind::sound, Kind::message, Kind::archive, Kind::pause, Kind::remove, Kind::power, Kind::sync};
  size_t index = 0;
  for (const auto& action : schedule.children("actions")) {
    Require(action.kind() == kinds[index++] && backup::domain::IsMember(action.kind(), Group::actions), "every action in order");
    Definition loaded;
    Require(Definition::Load(action.Save(), &loaded) && Bytes(loaded.Save()) == Bytes(action.Save()), "action codec");
    auto clone = action.Clone();
    Require(clone.SetField("alias", picojson::value(std::string("changed"))) && Bytes(clone.Save()) != Bytes(action.Save()),
            "action clone independent");
    auto malformed = action.Save();
    malformed["active"] = picojson::value(int64_t{1});
    Require(!Definition::Load(malformed, &loaded) && Bytes(loaded.Save()) == Bytes(action.Save()), "action invalid load atomic");
  }
  const Kind events[] = {Kind::time_event, Kind::device_event, Kind::system_event};
  index = 0;
  for (const auto& event : schedule.children("events"))
    Require(event.kind() == events[index++], "every event in order");
  const auto& copy = schedule.children("actions")[0];
  Require(copy.children("source_folders")[0].kind() == Kind::folder && copy.children("source_folders")[1].kind() == Kind::dynamic_folder &&
              copy.children("source_folders")[2].kind() == Kind::custom_folder,
          "all folder types");
  Require(copy.children("source_folders")[0].children("filters")[1].fields().at("alias").get<std::string>() == "*.dat",
          "filter order and values");
  Definition direct(schedule), assigned;
  assigned = schedule;
  auto actions = direct.children("actions");
  auto folders = actions[0].children("source_folders");
  auto filters = folders[0].children("filters");
  Require(filters[0].SetField("alias", picojson::value(std::string("*.new"))) && folders[0].ReplaceChildren("filters", filters) &&
              actions[0].ReplaceChildren("source_folders", folders) && direct.ReplaceChildren("actions", actions),
          "nested draft edits");
  Require(Bytes(direct.Save()) != original && Bytes(schedule.Save()) == original && Bytes(assigned.Save()) == original,
          "deep direct copy and assignment");
  assigned = assigned;
  Require(Bytes(assigned.Save()) == original, "self assignment");
  Require(!assigned.SetField("active", picojson::value(std::string("true"))) && !assigned.SetField("type", picojson::value(int64_t{6})) &&
              !assigned.ReplaceChildren("actions", schedule.children("events")) && !assigned.ReplaceChildren("unknown", actions) &&
              !assigned.SetField("actions", picojson::value(picojson::array())),
          "invalid draft mutations");
  Require(Bytes(assigned.Save()) == original, "failed mutations preserve draft");
  std::vector<Definition> collection{schedule};
  Require(!Definition::LoadCollection({picojson::value(schedule.Save())}, Group::actions, &collection) && collection.size() == 1 &&
              Bytes(collection[0].Save()) == original,
          "wrong group atomic and rejects recursive schedule before descending");
  Require(!Definition::Load(schedule.Save(), nullptr) && !Definition::LoadCollection({}, Group::schedules, nullptr), "null outputs");
  Require(!Definition::LoadCollection({}, static_cast<Group>(-1), &collection) && collection.size() == 1,
          "unknown collection group rejected even when empty");
}

void ValidationTests(const Definition& schedule) {
  Definition target = schedule;
  const auto original = Bytes(target.Save());
  for (const auto& field : {"active",
                            "read_only",
                            "delete_after_event",
                            "only_new_and_modified",
                            "copy_verify_contents",
                            "copy_allow_decrypted_destination",
                            "sync_delete_extra",
                            "sync_replace_read_only",
                            "content_only",
                            "sub_folders",
                            "delete_folders",
                            "delete_read_only",
                            "filters_exclude_mode",
                            "hibernate",
                            "force"}) {
    auto object = schedule.Save();
    object[field] = picojson::value(int64_t{0});
    Require(!Definition::Load(object, &target), "reject nonboolean option");
  }
  const std::pair<const char*, int64_t> limits[] = {{"type", INT32_MAX},
                                                    {"week_days_filter", 127},
                                                    {"periodicity_selected", 5},
                                                    {"periodicity_value", UINT32_MAX},
                                                    {"copy_full_source_every_value", UINT32_MAX},
                                                    {"copy_full_source_every_type", 3},
                                                    {"backups_since_full_source", UINT32_MAX},
                                                    {"filters_flags", UINT32_MAX},
                                                    {"custom_type", 2},
                                                    {"hkey", 2},
                                                    {"milliseconds", UINT32_MAX},
                                                    {"operation", 2},
                                                    {"device_state", 3},
                                                    {"message_icon", 6},
                                                    {"last_activation_time", 538572959},
                                                    {"event_activation_time", 538572959},
                                                    {"message_time", 32535215999LL}};
  for (const auto& limit : limits) {
    for (int64_t invalid : {-1LL, limit.second + 1}) {
      auto object = schedule.Save();
      object[limit.first] = picojson::value(invalid);
      Require(!Definition::Load(object, &target), "reject out of range integer");
    }
    auto object = schedule.Save();
    object[limit.first] = picojson::value(1.5);
    Require(!Definition::Load(object, &target), "reject fractional integer");
  }
  for (const char* field : {"alias", "info", "description", "configuration", "arguments", "device_name_mask"}) {
    for (const std::string invalid : {std::string("\0", 1),
                                      std::string("\xc0\xaf"),
                                      std::string("\xed\xa0\x80"),
                                      std::string("\xf4\x90\x80\x80"),
                                      std::string("\xe2\x82"),
                                      std::string("\xff")}) {
      auto object = schedule.Save();
      object[field] = picojson::value(invalid);
      Require(!Definition::Load(object, &target), "reject malformed UTF-8 or NUL");
    }
  }
  Require(Bytes(target.Save()) == original, "all malformed loads preserve output");
  for (int64_t minute : {0LL, 1LL, 538572959LL}) {
    picojson::object fields{{"last_activation_time", picojson::value(minute)}};
    Require(backup::domain::ValidateFields(fields), "calendar boundary accepted without Win32");
  }
  auto event = schedule.children("events")[0].Save();
  event["periodicity_value"] = picojson::value(int64_t{0});
  Require(!Definition::Load(event, &target), "zero enabled interval rejected");
  event["periodicity_selected"] = picojson::value(int64_t{2});
  event["periodicity_value"] = picojson::value(int64_t{2});
  Require(!Definition::Load(event, &target), "multi month interval rejected");
  event.erase("event_activation_time");
  Require(!Definition::Load(event, &target), "missing time activation rejected");
  auto copy = schedule.children("actions")[0].Save();
  copy["time_of_last_full_backup"] = picojson::value(INT64_MAX);
  Require(!Definition::Load(copy, &target), "future full backup relative to last backup rejected");
  auto sync = schedule.children("actions")[8].Save();
  sync["source_folders"] = picojson::value(picojson::array());
  Require(!Definition::Load(sync, &target), "empty Sync source rejected");
  sync = schedule.children("actions")[8].Save();
  auto destinations = sync.at("destination_folders").get<picojson::array>();
  destinations.push_back(destinations[0]);
  sync["destination_folders"] = picojson::value(destinations);
  Require(!Definition::Load(sync, &target), "multiple Sync targets rejected");
  auto object = schedule.Save();
  object.erase("events");
  Require(!Definition::Load(object, &target), "missing child array rejected");
  for (const char* reserved : {"owner_sid", "schedule_id", "action_id", "revision", "schema_version", "is_admin", "caller_sid"}) {
    object = schedule.Save();
    object[reserved] = picojson::value(std::string("forged"));
    Require(!Definition::Load(object, &target), "identity cannot be smuggled into configuration");
  }
  object = schedule.Save();
  object["hidden"] = picojson::value(schedule.Save());
  Require(!Definition::Load(object, &target), "unknown nested definitions rejected");
}

void OwnershipTests(const Definition& schedule) {
  const CallerIdentity owner{"S-1-5-21-1"}, other{"S-1-5-21-2"}, admin{"S-1-5-21-3", true};
  std::vector<std::string> ids;
  for (size_t i = 0; i < schedule.children("actions").size(); ++i)
    ids.push_back(Id(i + 2));
  OwnedSchedule owned;
  Require(!OwnedSchedule::Load(schedule.Save(), &owned), "ordinary load never infers legacy ownership");
  Require(OwnedSchedule::ImportLegacy(schedule, owner, Id(1), ids, "", false, &owned) == Result::ok, "explicit owner import");
  Require(owned.identity().owner_sid == owner.sid && owned.identity().schedule_id == Id(1) && owned.identity().revision == 1 &&
              owned.action_ids() == ids && !owned.definition().fields().at("active").get<bool>(),
          "stable IDs and disabled pending review");
  const auto original = Bytes(owned.Save());
  OwnedSchedule roundtrip;
  Require(OwnedSchedule::Load(owned.Save(), &roundtrip) && Bytes(roundtrip.Save()) == original, "owned envelope roundtrip");
  auto malformed = owned.Save();
  malformed["is_admin"] = picojson::value(true);
  Require(!OwnedSchedule::Load(malformed, &roundtrip) && Bytes(roundtrip.Save()) == original,
          "reject forged privilege metadata atomically");
  malformed = owned.Save();
  malformed.erase("identity");
  Require(!OwnedSchedule::Load(malformed, &roundtrip), "missing identity rejected");
  auto duplicate_ids = ids;
  duplicate_ids[1] = duplicate_ids[0];
  Require(OwnedSchedule::ImportLegacy(schedule, owner, Id(1), duplicate_ids, "", false, &roundtrip) == Result::invalid,
          "duplicate action IDs rejected");
  duplicate_ids = ids;
  duplicate_ids[0] = Id(1);
  Require(OwnedSchedule::ImportLegacy(schedule, owner, Id(1), duplicate_ids, "", false, &roundtrip) == Result::invalid,
          "schedule action ID collision rejected");
  Require(OwnedSchedule::ImportLegacy(schedule, owner, Id(1), {}, "", false, &roundtrip) == Result::invalid, "missing action IDs rejected");
  Require(OwnedSchedule::ImportLegacy(schedule, owner, Id(1), ids, other.sid, true, &roundtrip) != Result::ok &&
              Bytes(roundtrip.Save()) == original,
          "ordinary owner spoof rejected");
  Require(OwnedSchedule::ImportLegacy(schedule, admin, Id(1), ids, other.sid, false, &roundtrip) != Result::ok,
          "admin needs explicit owner selection");
  Require(OwnedSchedule::ImportLegacy(schedule, admin, Id(1), ids, other.sid, true, &roundtrip) == Result::ok &&
              roundtrip.identity().owner_sid == other.sid,
          "explicit admin import");
  Require(owned.Update(other, owned, 1) == Result::not_found && Bytes(owned.Save()) == original, "foreign update denied");
  Require(owned.Update(owner, roundtrip, 1) == Result::ownership_change && Bytes(owned.Save()) == original, "owner immutable");
  Require(owned.Update(owner, owned, 2) == Result::conflict && Bytes(owned.Save()) == original, "stale revision rejected");
  Require(owned.Update(admin, owned, 1) == Result::ok && owned.identity().revision == 2 && owned.identity().owner_sid == owner.sid &&
              owned.action_ids() == ids,
          "admin update retains owner and action IDs");
  auto edited = owned.Save();
  auto& edited_definition = edited.at("definition").get<picojson::object>();
  edited_definition["alias"] = picojson::value(std::string("new name"));
  auto& reordered = edited_definition.at("actions").get<picojson::array>();
  std::swap(reordered[0], reordered[1]);
  auto& reordered_ids = edited.at("action_ids").get<picojson::array>();
  std::swap(reordered_ids[0], reordered_ids[1]);
  Require(OwnedSchedule::Load(edited, &roundtrip) && owned.Update(owner, roundtrip, 2) == Result::ok && owned.identity().revision == 3 &&
              owned.action_ids()[0] == ids[1] && owned.action_ids()[1] == ids[0] &&
              owned.definition().children("actions")[0].kind() == Kind::execute &&
              owned.definition().fields().at("alias").get<std::string>() == "new name",
          "edit and reorder retain paired action IDs");
  const auto after_edit = Bytes(owned.Save());
  edited = owned.Save();
  edited.at("identity").get<picojson::object>()["schedule_id"] = picojson::value(Id(999));
  Require(OwnedSchedule::Load(edited, &roundtrip) && owned.Update(owner, roundtrip, 3) == Result::ownership_change &&
              Bytes(owned.Save()) == after_edit,
          "schedule ID immutable on update");
  edited = owned.Save();
  edited.at("identity").get<picojson::object>()["revision"] = picojson::value(INT64_MAX);
  Require(OwnedSchedule::Load(edited, &roundtrip) && roundtrip.Update(owner, roundtrip, INT64_MAX) == Result::revision_exhausted,
          "revision exhaustion fails closed");
  edited = owned.Save();
  edited.at("action_ids").get<picojson::array>()[0] = picojson::value(std::string("not-an-id"));
  Require(!OwnedSchedule::Load(edited, &roundtrip), "malformed persisted action ID rejected");
  Require(!OwnedSchedule::Load(owned.Save(), nullptr) &&
              OwnedSchedule::ImportLegacy(schedule, owner, Id(1), ids, "", false, nullptr) == Result::invalid,
          "owned null outputs rejected");
  for (auto operation : {backup::contracts::Operation::read,
                         backup::contracts::Operation::update,
                         backup::contracts::Operation::remove,
                         backup::contracts::Operation::run,
                         backup::contracts::Operation::cancel,
                         backup::contracts::Operation::history,
                         backup::contracts::Operation::logs,
                         backup::contracts::Operation::subscribe,
                         backup::contracts::Operation::export_configuration}) {
    Require(backup::contracts::CanAccess(owner, owned.identity(), operation) &&
                !backup::contracts::CanAccess(other, owned.identity(), operation) &&
                backup::contracts::CanAccess(admin, owned.identity(), operation),
            "own only and elevated all owner operations");
  }
}
}  // namespace

int main(int argc, char** argv) {
  try {
    Require(argc == 2, "pass the legacy fixture path");
    const Definition fixture = Fixture(argv[1]);
    ModelTests(fixture);
    ValidationTests(fixture);
    OwnershipTests(fixture);
    std::cout << "domain checks passed: " << checks << '\n';
    return 0;
  } catch (const std::exception& error) {
    std::cerr << "domain regression failure: " << error.what() << '\n';
    return 1;
  }
}
