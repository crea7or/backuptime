#include "stdafx.h"

#include "domain_adapter_tests.h"

#include <iostream>
#include <stdexcept>
#include <string>

#include "action_copy.h"
#include "action_sync.h"
#include "domain/model.h"
#include "folder_custom.h"
#include "schedules_container.h"
#include "test_support.h"

namespace {
size_t checks = 0;

void Require(bool value, const char* message) {
  ++checks;
  if (!value)
    throw std::runtime_error(std::string("domain adapter: ") + message);
}

using backup::domain::Kind;
static_assert(static_cast<int>(Kind::schedule) == TYPE_SCHEDULE, "schedule ABI");
static_assert(static_cast<int>(Kind::copy) == TYPE_ACTION_COPY && static_cast<int>(Kind::execute) == TYPE_ACTION_EXECUTE &&
                  static_cast<int>(Kind::sound) == TYPE_ACTION_PLAYSOUND && static_cast<int>(Kind::message) == TYPE_ACTION_SHOWMESSAGE &&
                  static_cast<int>(Kind::archive) == TYPE_ACTION_7ZIP && static_cast<int>(Kind::pause) == TYPE_ACTION_PAUSE &&
                  static_cast<int>(Kind::remove) == TYPE_ACTION_DELETE && static_cast<int>(Kind::power) == TYPE_ACTION_POWER &&
                  static_cast<int>(Kind::sync) == TYPE_ACTION_SYNC,
              "action ABI");
static_assert(static_cast<int>(Kind::time_event) == TYPE_EVENT_TIME && static_cast<int>(Kind::device_event) == TYPE_EVENT_DEVICE &&
                  static_cast<int>(Kind::system_event) == TYPE_EVENT_SYSTEM,
              "event ABI");
static_assert(static_cast<int>(Kind::folder) == TYPE_FOLDER && static_cast<int>(Kind::dynamic_folder) == TYPE_FOLDER_DYNAMIC &&
                  static_cast<int>(Kind::custom_folder) == TYPE_FOLDER_CUSTOM && static_cast<int>(Kind::filter) == TYPE_FILTER,
              "folder/filter ABI");
}  // namespace

void RunDomainAdapterTests() {
  checks = 0;
  picojson::value fixture;
  Require(picojson::parse(fixture, test_support::Read(L"..\\..\\..\\tests\\fixtures\\domain-legacy.json")).empty(), "fixture parses");
  auto object = fixture.get<picojson::object>();
  SchedulesContainer desktop;
  Require(desktop.Load(object, "schedules") && desktop.GetEntriesCount() == 1, "desktop accepts independent legacy fixture");
  auto* schedule = dynamic_cast<Schedule*>(desktop.GetEntry(0));
  Require(schedule && schedule->GetActions()->GetEntriesCount() == 9 && schedule->GetEvents()->GetEntriesCount() == 3 &&
              schedule->IsActive() && schedule->IsDeleteAfterEvent(),
          "all definitions retained");
  auto* copy = dynamic_cast<ActionCopy*>(schedule->GetActions()->GetEntry(0));
  auto* sync = dynamic_cast<ActionSync*>(schedule->GetActions()->GetEntry(8));
  Require(copy && copy->GetAllowDecryptedDestination() && !copy->GetVerifyContents() && copy->GetBackupsSinceFullSource() == 2,
          "legacy copy defaults and progress");
  Require(sync && !sync->GetAllowDecryptedDestination() && sync->GetVerifyContents(), "new fidelity options retained");
  Require(copy->GetSourceFolders()->GetEntry(2)->GetType() == TYPE_FOLDER_CUSTOM &&
              static_cast<FolderCustom*>(copy->GetSourceFolders()->GetEntry(2))->GetCustomType() == CUSTOM_FOLDER_TYPE::ENVIRONMENT,
          "custom folder policy retained");
  picojson::object saved;
  Require(desktop.Save(saved, "schedules"), "desktop export through domain validation");
  const auto& exported = saved.at("schedules").get<picojson::array>()[0].get<picojson::object>();
  backup::domain::Definition definition;
  Require(backup::domain::Definition::Load(exported, &definition), "domain accepts desktop export");
  const auto& actions = definition.children("actions");
  Require(actions[0].fields().at("alias").get<std::string>() == "copy" && actions[8].kind() == Kind::sync &&
              actions[1].fields().at("arguments").get<std::string>() == "--example" &&
              actions[5].fields().at("milliseconds").get<int64_t>() == 1234 && actions[7].fields().at("operation").get<int64_t>() == 2,
          "independent values and action order");
  Require(actions[0].children("source_folders")[0].fields().at("filters_flags").get<int64_t>() == 5 &&
              !actions[0].children("source_folders")[0].fields().at("filters_exclude_mode").get<bool>() &&
              actions[0].children("source_folders")[0].children("filters")[0].fields().at("alias").get<std::string>() == "*.txt",
          "filter options retained");
  SchedulesContainer reloaded;
  Require(reloaded.Load(saved, "schedules"), "desktop accepts domain export");
  picojson::object second;
  Require(reloaded.Save(second, "schedules") && picojson::value(saved).serialize() == picojson::value(second).serialize(),
          "canonical roundtrip including progress and optional defaults");
  auto bad = object;
  auto& bad_schedule = bad["schedules"].get<picojson::array>()[0].get<picojson::object>();
  bad_schedule["actions"].get<picojson::array>().push_back(picojson::value(bad_schedule));
  Entry* original = desktop.GetEntry(0);
  Require(!desktop.Load(bad, "schedules") && desktop.GetEntry(0) == original, "whole malformed hierarchy rejected before replacement");
  schedule->SetListItem(19);
  Schedule direct(*schedule), assigned;
  assigned.SetListItem(21);
  assigned = *schedule;
  Require(direct.GetListItem() == -1 && assigned.GetListItem() == 21 && schedule->GetListItem() == 19,
          "UI observer state detached on copy, preserved on assignment");
  Require(!exported.count("identity") && !exported.count("owner_sid") && !exported.count("schedule_id"),
          "legacy load invents no ownership");
  for (int64_t minute : {0LL, 1LL, 15848640LL, 36543675LL, 538572959LL, 538572960LL, INT64_MAX}) {
    CompactTime native(0);
    picojson::object fields{{"last_activation_time", picojson::value(minute)}};
    Require(backup::domain::ValidateFields(fields) == native.SetFromMinutes(static_cast<uint64_t>(minute)),
            "pure calendar validation matches legacy Win32 conversion at boundaries");
  }
  for (const std::string text : {std::string("ascii"),
                                 std::string("\xc2\x80"),
                                 std::string("\xdf\xbf"),
                                 std::string("\xe0\xa0\x80"),
                                 std::string("\xed\x9f\xbf"),
                                 std::string("\xee\x80\x80"),
                                 std::string("\xf0\x90\x80\x80"),
                                 std::string("\xf4\x8f\xbf\xbf"),
                                 std::string("\x80"),
                                 std::string("\xe0\x80\x80"),
                                 std::string("\xf0\x80\x80\x80"),
                                 std::string("\xed\xa0\x80"),
                                 std::string("\xf5\x80\x80\x80"),
                                 std::string("\xc2")}) {
    picojson::object fields{{"alias", picojson::value(text)}};
    Require(backup::domain::ValidateFields(fields) ==
                (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text.data(), static_cast<int>(text.size()), nullptr, 0) != 0),
            "pure UTF-8 validation matches strict Windows decoding");
  }
  std::cout << "domain desktop adapters passed " << checks << " checks\n";
}
