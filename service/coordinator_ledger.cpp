#include "stdafx.h"

#include <algorithm>
#include <set>
#include <stdexcept>

#include "coordinator_state.h"
#include "migration.h"

namespace backup {
namespace service {
namespace {
using Value = picojson::value;
using Object = picojson::object;
using Array = picojson::array;

template <typename T>
const T& As(const Value& value) {
  if (!value.is<T>())
    throw std::invalid_argument("ledger type");
  return value.get<T>();
}

void Keys(const Object& value, std::initializer_list<const char*> names) {
  if (value.size() != names.size())
    throw std::invalid_argument("ledger fields");
  for (auto name : names)
    if (!value.count(name))
      throw std::invalid_argument("ledger field");
}

std::string Text(const Object& value, const char* key) {
  const auto& text = As<std::string>(value.at(key));
  if (text.size() > 512 || Utf8(Wide(text)) != text)
    throw std::invalid_argument("ledger text");
  return text;
}

int64_t Number(const Object& value, const char* key, int64_t low = 0, int64_t high = INT64_MAX) {
  auto number = As<int64_t>(value.at(key));
  if (number < low || number > high)
    throw std::invalid_argument("ledger number");
  return number;
}

void Add(CoordinatorState* state, ChangeRecord record) {
  if (!state->journal_owners.count(record.owner_sid)) {
    if (state->journal_owners.size() == kMaximumJournalOwners) {
      const auto victim = state->journal_owners.begin()->first;
      state->journal_owners.erase(victim);
      state->changes.erase(std::remove_if(state->changes.begin(),
                                          state->changes.end(),
                                          [&](const auto& item) {
                                            return item.owner_sid == victim;
                                          }),
                           state->changes.end());
    }
    state->journal_owners.emplace(record.owner_sid, JournalOwner{NewId(), 0});
  }
  auto& owner = state->journal_owners.at(record.owner_sid);
  if (owner.sequence >= INT64_MAX) {
    owner = {NewId(), 0};
    state->changes.erase(std::remove_if(state->changes.begin(),
                                        state->changes.end(),
                                        [&](const auto& item) {
                                          return item.owner_sid == record.owner_sid;
                                        }),
                         state->changes.end());
  }
  record.sequence = ++owner.sequence;
  record.id = NewId();
  while (std::count_if(state->changes.begin(), state->changes.end(), [&](const auto& item) {
           return item.owner_sid == record.owner_sid;
         }) >= 64)
    state->changes.erase(std::find_if(state->changes.begin(), state->changes.end(), [&](const auto& item) {
      return item.owner_sid == record.owner_sid;
    }));
  if (state->changes.size() == kMaximumChanges)
    state->changes.erase(state->changes.begin());
  state->changes.push_back(std::move(record));
}
}  // namespace

picojson::value ChangeValue(const ChangeRecord& record) {
  return Value(Object{{"id", Value(record.id)},
                      {"owner_sid", Value(record.owner_sid)},
                      {"actor_sid", Value(record.actor_sid)},
                      {"subject_id", Value(record.subject_id)},
                      {"kind", Value(record.kind)},
                      {"sequence", Value(static_cast<int64_t>(record.sequence))},
                      {"revision", Value(static_cast<int64_t>(record.revision))},
                      {"error", Value(static_cast<int64_t>(record.error))},
                      {"minute", Value(record.minute)}});
}

void AppendChanges(CoordinatorState* candidate, const CoordinatorState& previous, const MutationReceipt* receipt, int64_t minute) {
  if (!ValidMinute(minute))
    minute = -1;
  if (receipt)
    Add(candidate,
        {"",
         receipt->owner_sid,
         receipt->actor_sid,
         receipt->subject_id,
         std::string("command_") + contracts::CommandName(receipt->command) + "_" + contracts::StatusName(receipt->status),
         0,
         0,
         0,
         minute});
  if (!receipt) {
    for (const auto& pair : candidate->schedules) {
      const auto old = previous.schedules.find(pair.first);
      if (old == previous.schedules.end() || old->second.schedule.identity().revision != pair.second.schedule.identity().revision)
        Add(candidate,
            {"",
             pair.second.schedule.identity().owner_sid,
             pair.second.schedule.identity().owner_sid,
             pair.first,
             "schedule_saved",
             0,
             pair.second.schedule.identity().revision,
             0,
             minute});
    }
    for (const auto& pair : previous.schedules)
      if (!candidate->schedules.count(pair.first))
        Add(candidate,
            {"",
             pair.second.schedule.identity().owner_sid,
             pair.second.schedule.identity().owner_sid,
             pair.first,
             "schedule_removed",
             0,
             pair.second.schedule.identity().revision,
             0,
             minute});
  }
  for (const auto& pair : candidate->jobs) {
    const auto old = previous.jobs.find(pair.first);
    if (old != previous.jobs.end())
      for (const auto& id : pair.second.power_intents)
        if (std::find(old->second.power_intents.begin(), old->second.power_intents.end(), id) == old->second.power_intents.end())
          Add(candidate,
              {"",
               pair.second.snapshot.identity().owner_sid,
               pair.second.snapshot.identity().owner_sid,
               pair.first,
               "power_admitted_" + id,
               0,
               pair.second.snapshot.identity().revision,
               0,
               minute});

    if (old == previous.jobs.end() || old->second.status != pair.second.status)
      Add(candidate,
          {"",
           pair.second.snapshot.identity().owner_sid,
           pair.second.snapshot.identity().owner_sid,
           pair.first,
           pair.second.status == JobStatus::accepted ? "job_accepted" : "job_finished",
           0,
           pair.second.snapshot.identity().revision,
           pair.second.result.error,
           minute});
  }
}

picojson::value SaveIpcState(const CoordinatorState& state) {
  if (state.receipts.size() > kMaximumReceipts || state.changes.size() > kMaximumChanges ||
      state.journal_owners.size() > kMaximumJournalOwners)
    throw std::invalid_argument("ledger bounds");
  Array receipts, owners, changes;
  for (const auto& receipt : state.receipts)
    receipts.emplace_back(Object{{"request_id", Value(receipt.key.request_id)},
                                 {"epoch", Value(receipt.key.epoch)},
                                 {"digest", Value(receipt.key.digest)},
                                 {"actor_sid", Value(receipt.actor_sid)},
                                 {"owner_sid", Value(receipt.owner_sid)},
                                 {"subject_id", Value(receipt.subject_id)},
                                 {"administrator", Value(receipt.administrator)},
                                 {"command", Value(static_cast<int64_t>(receipt.command))},
                                 {"status", Value(static_cast<int64_t>(receipt.status))},
                                 {"reply", Value(receipt.reply)}});
  for (const auto& pair : state.journal_owners)
    owners.emplace_back(Object{{"owner_sid", Value(pair.first)},
                               {"epoch", Value(pair.second.epoch)},
                               {"sequence", Value(static_cast<int64_t>(pair.second.sequence))}});
  for (const auto& record : state.changes)
    changes.push_back(ChangeValue(record));
  return Value(Object{{"request_epoch", Value(state.request_epoch)},
                      {"receipts", Value(receipts)},
                      {"owners", Value(owners)},
                      {"changes", Value(changes)}});
}

bool LoadIpcState(const picojson::value& value, CoordinatorState* state) {
  try {
    const auto& root = As<Object>(value);
    Keys(root, {"request_epoch", "receipts", "owners", "changes"});
    state->request_epoch = Text(root, "request_epoch");
    const auto& receipts = As<Array>(root.at("receipts"));
    const auto& owners = As<Array>(root.at("owners"));
    const auto& changes = As<Array>(root.at("changes"));
    if ((!state->request_epoch.empty() && !contracts::IsStableId(state->request_epoch)) || receipts.size() > kMaximumReceipts ||
        owners.size() > kMaximumJournalOwners || changes.size() > kMaximumChanges ||
        (state->request_epoch.empty() && (!receipts.empty() || !owners.empty() || !changes.empty())))
      return false;
    std::set<std::string> keys;
    for (const auto& item : receipts) {
      const auto& object = As<Object>(item);
      Keys(object,
           {"request_id", "epoch", "digest", "actor_sid", "owner_sid", "subject_id", "administrator", "command", "status", "reply"});
      MutationReceipt receipt;
      receipt.key = {Text(object, "request_id"), Text(object, "epoch"), Text(object, "digest")};
      receipt.actor_sid = Text(object, "actor_sid");
      receipt.owner_sid = Text(object, "owner_sid");
      receipt.subject_id = Text(object, "subject_id");
      receipt.administrator = As<bool>(object.at("administrator"));
      receipt.command =
          static_cast<contracts::Command>(Number(object, "command", 0, static_cast<int64_t>(contracts::Command::import_configuration)));
      receipt.status = static_cast<contracts::Status>(Number(object, "status", 0, static_cast<int64_t>(contracts::Status::item_too_large)));
      receipt.reply = As<Object>(object.at("reply"));
      if (!contracts::IsMutation(receipt.command) || !contracts::IsStableId(receipt.key.request_id) ||
          receipt.key.epoch != state->request_epoch || receipt.key.digest.size() != 64 ||
          !std::all_of(receipt.key.digest.begin(),
                       receipt.key.digest.end(),
                       [](char c) {
                         return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f');
                       }) ||
          !contracts::IsOwnerSid(receipt.actor_sid) || !contracts::IsOwnerSid(receipt.owner_sid) ||
          (!receipt.subject_id.empty() && !contracts::IsStableId(receipt.subject_id)) || receipt.reply.size() > 4 ||
          !keys.insert(receipt.actor_sid + ":" + receipt.key.request_id).second)
        return false;
      for (const auto& field : receipt.reply) {
        if (field.first == "revision") {
          if (!field.second.is<int64_t>() || field.second.get<int64_t>() < 1)
            return false;
        } else if (field.first == "id" || field.first == "epoch") {
          if (!field.second.is<std::string>() || !contracts::IsStableId(field.second.get<std::string>()))
            return false;
        } else if (field.first == "owner_sid") {
          if (!field.second.is<std::string>() || field.second.get<std::string>() != receipt.owner_sid)
            return false;
        } else if (receipt.command == contracts::Command::import_configuration && field.first == "source_sha256") {
          if (!field.second.is<std::string>() || !IsSha256(field.second.get<std::string>()))
            return false;
        } else if (receipt.command == contracts::Command::import_configuration && field.first == "schedule_ids") {
          if (!field.second.is<Array>() || field.second.get<Array>().size() > kMaximumLegacySchedules)
            return false;
          std::set<std::string> unique;
          for (const auto& id : field.second.get<Array>())
            if (!id.is<std::string>() || !contracts::IsStableId(id.get<std::string>()) || !unique.insert(id.get<std::string>()).second)
              return false;
        } else
          return false;
      }
      const auto status = receipt.status;
      if ((status != contracts::Status::ok && status != contracts::Status::invalid && status != contracts::Status::not_found &&
           status != contracts::Status::conflict && status != contracts::Status::busy) ||
          (!receipt.administrator && receipt.actor_sid != receipt.owner_sid))
        return false;
      if (status != contracts::Status::ok) {
        if (!receipt.reply.empty())
          return false;
      } else {
        if (receipt.command == contracts::Command::import_configuration)
          Keys(receipt.reply, {"id", "owner_sid", "source_sha256", "schedule_ids"});
        else if (receipt.command == contracts::Command::create || receipt.command == contracts::Command::create_for_owner ||
                 receipt.command == contracts::Command::update)
          Keys(receipt.reply, {"id", "owner_sid", "revision"});
        else
          Keys(receipt.reply, {"id", "owner_sid"});
        if (Text(receipt.reply, "id") != receipt.subject_id || Text(receipt.reply, "owner_sid") != receipt.owner_sid)
          return false;
      }
      state->receipts.push_back(std::move(receipt));
    }
    for (const auto& item : owners) {
      const auto& object = As<Object>(item);
      Keys(object, {"owner_sid", "epoch", "sequence"});
      const auto owner = Text(object, "owner_sid"), epoch = Text(object, "epoch");
      if (!contracts::IsOwnerSid(owner) || !contracts::IsStableId(epoch) ||
          !state->journal_owners.emplace(owner, JournalOwner{epoch, static_cast<uint64_t>(Number(object, "sequence"))}).second)
        return false;
    }
    std::map<std::string, uint64_t> last;
    std::map<std::string, size_t> counts;
    std::set<std::string> ids;
    for (const auto& item : changes) {
      const auto& object = As<Object>(item);
      Keys(object, {"id", "owner_sid", "actor_sid", "subject_id", "kind", "sequence", "revision", "error", "minute"});
      ChangeRecord record{Text(object, "id"),
                          Text(object, "owner_sid"),
                          Text(object, "actor_sid"),
                          Text(object, "subject_id"),
                          Text(object, "kind"),
                          static_cast<uint64_t>(Number(object, "sequence", 1)),
                          static_cast<uint64_t>(Number(object, "revision")),
                          static_cast<DWORD>(Number(object, "error", 0, MAXDWORD)),
                          Number(object, "minute", -1, 538572959)};
      const auto owner = state->journal_owners.find(record.owner_sid);
      if (!contracts::IsStableId(record.id) || !ids.insert(record.id).second || !contracts::IsOwnerSid(record.actor_sid) ||
          (!record.subject_id.empty() && !contracts::IsStableId(record.subject_id)) || owner == state->journal_owners.end() ||
          (last[record.owner_sid] && record.sequence != last[record.owner_sid] + 1) || record.sequence > owner->second.sequence ||
          ++counts[record.owner_sid] > 64 || record.kind.empty())
        return false;
      last[record.owner_sid] = record.sequence;
      state->changes.push_back(std::move(record));
    }
    for (const auto& pair : last)
      if (state->journal_owners.at(pair.first).sequence != pair.second)
        return false;
    return true;
  } catch (const std::exception&) {
    return false;
  }
}
}  // namespace service
}  // namespace backup
