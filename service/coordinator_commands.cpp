#include "stdafx.h"

#include <algorithm>
#include <stdexcept>

#include "coordinator.h"

namespace backup {
namespace service {
namespace {
using Status = contracts::Status;
using Command = contracts::Command;

class ScopedBusy {
 public:

  explicit ScopedBusy(bool& value) : value_(value) {
    value_ = true;
  }

  ~ScopedBusy() {
    value_ = false;
  }

 private:

  bool& value_;
};

Status StatusOf(CoordinatorResult result) {
  switch (result) {
    case CoordinatorResult::ok:
      return Status::ok;
    case CoordinatorResult::invalid:
      return Status::invalid;
    case CoordinatorResult::not_found:
      return Status::not_found;
    case CoordinatorResult::conflict:
      return Status::conflict;
    case CoordinatorResult::busy:
      return Status::busy;
    default:
      return Status::unavailable;
  }
}

bool ValidKey(const RequestKey& key) {
  return contracts::IsStableId(key.request_id) && contracts::IsStableId(key.epoch) && key.digest.size() == 64 &&
         std::all_of(key.digest.begin(), key.digest.end(), [](char c) {
           return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f');
         });
}
}  // namespace

std::string Coordinator::RequestEpoch() const {
  return OnThread() ? state_.request_epoch : std::string();
}

JournalView Coordinator::Journal(const contracts::CallerIdentity& caller) const {
  JournalView view;
  if (!OnThread() || !contracts::IsOwnerSid(caller.sid))
    return view;
  for (const auto& pair : state_.journal_owners)
    if (caller.elevated_administrator || caller.sid == pair.first)
      view.owners.emplace(pair);
  for (const auto& record : state_.changes)
    if (caller.elevated_administrator || caller.sid == record.owner_sid)
      view.changes.push_back(record);
  return view;
}

MutationReply Coordinator::ExecuteMutation(const contracts::CallerIdentity& caller, const Mutation& mutation) {
  if (!OnThread() || busy_ || pending_receipt_)
    return {Status::busy, {}};
  if (!running())
    return {};
  if (!contracts::IsOwnerSid(caller.sid) || !ValidKey(mutation.key) || !contracts::IsMutation(mutation.command))
    return {Status::invalid, {}};
  for (const auto& receipt : state_.receipts)
    if (receipt.actor_sid == caller.sid && receipt.key.request_id == mutation.key.request_id) {
      if (receipt.key.epoch != mutation.key.epoch)
        return {Status::request_expired, {}};
      if (receipt.administrator != caller.elevated_administrator || (!caller.elevated_administrator && receipt.owner_sid != caller.sid))
        return {Status::not_found, {}};
      if (receipt.key.digest != mutation.key.digest || receipt.command != mutation.command)
        return {Status::request_mismatch, {}};
      return {receipt.status, receipt.reply};
    }
  const auto record_only = [this](CoordinatorState candidate) {
    ScopedBusy call(busy_);
    return Commit(std::move(candidate));
  };
  const auto enrolled = [this](const std::string& owner) {
    ScopedBusy call(busy_);
    return host_.Ready(owner);
  };
  if (mutation.key.epoch != state_.request_epoch)
    return {Status::request_expired, {}};
  if (state_.receipts.size() == kMaximumReceipts) {
    auto candidate = state_;
    candidate.receipts.clear();
    candidate.request_epoch = NewId();
    return record_only(std::move(candidate)) ? MutationReply{Status::request_expired, {}} : MutationReply{};
  }
  MutationReceipt receipt;
  receipt.key = mutation.key;
  receipt.actor_sid = caller.sid;
  receipt.owner_sid = caller.sid;
  receipt.administrator = caller.elevated_administrator;
  receipt.command = mutation.command;
  receipt.subject_id = mutation.id;
  pending_receipt_ = &receipt;

  struct Reset {
    MutationReceipt*& pointer;

    ~Reset() {
      pointer = nullptr;
    }
  } reset{pending_receipt_};

  try {
    CoordinatorResult result = CoordinatorResult::invalid;
    if (mutation.command == Command::import_configuration) {
      if (!IsSha256(mutation.source_sha256))
        result = CoordinatorResult::invalid;
      else {
        auto candidate = state_;
        picojson::array ids;
        const auto status = AppendLegacy(caller, mutation.owner_sid, mutation.owner_confirmed, mutation.legacy, &candidate, &ids);
        if (status == Status::ok) {
          receipt.owner_sid = mutation.owner_sid;
          receipt.subject_id = NewId();
          receipt.reply = {{"id", picojson::value(receipt.subject_id)},
                           {"owner_sid", picojson::value(receipt.owner_sid)},
                           {"source_sha256", picojson::value(mutation.source_sha256)},
                           {"schedule_ids", picojson::value(ids)}};
          return record_only(std::move(candidate)) ? MutationReply{Status::ok, receipt.reply} : MutationReply{};
        }
        result = status == Status::not_found  ? CoordinatorResult::not_found
                 : status == Status::busy     ? CoordinatorResult::busy
                 : status == Status::conflict ? CoordinatorResult::conflict
                                              : CoordinatorResult::invalid;
      }
    } else if (mutation.command == Command::create || mutation.command == Command::create_for_owner) {
      const bool foreign = mutation.command == Command::create_for_owner;
      if (foreign && !caller.elevated_administrator)
        result = CoordinatorResult::not_found;
      else if (mutation.definition.kind() != domain::Kind::schedule || (foreign && !contracts::IsOwnerSid(mutation.owner_sid)))
        result = CoordinatorResult::invalid;
      else if (foreign && !enrolled(mutation.owner_sid))
        result = CoordinatorResult::unavailable;
      else {
        domain::OwnedSchedule schedule;
        std::vector<std::string> ids;
        for (const auto& action : mutation.definition.children("actions")) {
          (void)action;
          ids.push_back(NewId());
        }
        if (domain::OwnedSchedule::ImportLegacy(mutation.definition, caller, NewId(), ids, mutation.owner_sid, foreign, &schedule) !=
            contracts::Result::ok)
          result = CoordinatorResult::invalid;
        else {
          auto json = schedule.Save();
          json["definition"] = picojson::value(mutation.definition.Save());
          if (!domain::OwnedSchedule::Load(json, &schedule))
            result = CoordinatorResult::invalid;
          else {
            receipt.owner_sid = schedule.identity().owner_sid;
            receipt.subject_id = schedule.identity().schedule_id;
            receipt.reply = {{"id", picojson::value(receipt.subject_id)},
                             {"owner_sid", picojson::value(receipt.owner_sid)},
                             {"revision", picojson::value(int64_t{1})}};
            result = Put(caller, schedule, 0);
          }
        }
      }
    } else if (mutation.command == Command::cancel) {
      const auto found = state_.jobs.find(mutation.id);
      if (found == state_.jobs.end() || !contracts::CanAccess(caller, found->second.snapshot.identity(), contracts::Operation::cancel))
        result = CoordinatorResult::not_found;
      else {
        receipt.owner_sid = found->second.snapshot.identity().owner_sid;
        receipt.reply = {{"id", picojson::value(mutation.id)}, {"owner_sid", picojson::value(receipt.owner_sid)}};
        result = Cancel(caller, mutation.id);
      }
    } else {
      const auto found = state_.schedules.find(mutation.id);
      if (found == state_.schedules.end() || !contracts::CanAccess(caller, found->second.schedule.identity(), contracts::Operation::update))
        result = CoordinatorResult::not_found;
      else {
        receipt.owner_sid = found->second.schedule.identity().owner_sid;
        receipt.reply = {{"id", picojson::value(mutation.id)}, {"owner_sid", picojson::value(receipt.owner_sid)}};
        if (mutation.command == Command::update) {
          auto json = found->second.schedule.Save();
          picojson::array ids;
          bool valid = mutation.definition.kind() == domain::Kind::schedule;
          const auto& stored_ids = found->second.schedule.action_ids();
          for (const auto& id : mutation.action_ids) {
            if (!id.empty() && std::find(stored_ids.begin(), stored_ids.end(), id) == stored_ids.end())
              valid = false;
            ids.emplace_back(id.empty() ? NewId() : id);
          }
          json["definition"] = picojson::value(mutation.definition.Save());
          json["action_ids"] = picojson::value(ids);
          domain::OwnedSchedule schedule;
          if (!valid || !domain::OwnedSchedule::Load(json, &schedule))
            result = CoordinatorResult::invalid;
          else {
            const auto revision = found->second.schedule.identity().revision;
            if (revision < INT64_MAX)
              receipt.reply["revision"] = picojson::value(static_cast<int64_t>(revision + 1));
            result = Put(caller, schedule, mutation.expected_revision);
          }
        } else if (mutation.command == Command::remove)
          result = Remove(caller, mutation.id, mutation.expected_revision);
        else if (mutation.command == Command::run)
          result = Run(caller, mutation.id);
      }
    }
    const Status status = StatusOf(result);
    if (status == Status::unavailable)
      return {};
    if (status != Status::ok) {
      receipt.status = status;
      receipt.reply.clear();
    }
    const auto recorded = std::find_if(state_.receipts.begin(), state_.receipts.end(), [&](const auto& item) {
      return item.actor_sid == caller.sid && item.key.request_id == mutation.key.request_id;
    });
    if (recorded == state_.receipts.end() && !record_only(state_))
      return {};
    return {receipt.status, receipt.reply};
  } catch (const std::exception&) {
    return {};
  }
}
}  // namespace service
}  // namespace backup
