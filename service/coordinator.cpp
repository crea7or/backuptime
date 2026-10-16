#include "stdafx.h"

#include "coordinator.h"

#include <algorithm>
#include <stdexcept>

#include "../picojson_utils.h"

namespace backup {
namespace service {
namespace {
bool Active(const domain::OwnedSchedule& schedule) {
  return picojson::getBool(schedule.definition().fields(), "active", true);
}

void DiscardPending(CoordinatorState* state, const std::string& id) {
  auto& values = state->pending;
  values.erase(std::remove_if(values.begin(),
                              values.end(),
                              [&](const PendingTrigger& trigger) {
                                return trigger.schedule_id == id;
                              }),
               values.end());
}

std::string EventKey(const domain::Definition& event) {
  auto json = event.Save();
  json.erase("last_activation_time");
  return picojson::value(json).serialize();
}

ScheduleState UpdatedState(const domain::OwnedSchedule& value, const ScheduleState* previous) {
  ScheduleState result;
  result.schedule = value;
  if (previous) {
    // Configuration edits cannot overwrite coordinator-owned activation/progress.
    auto json = value.Save();
    auto& fields = json.at("definition").get<picojson::object>();
    const auto last = previous->schedule.definition().fields().find("last_activation_time");
    fields.erase("last_activation_time");
    if (last != previous->schedule.definition().fields().end())
      fields.emplace(*last);
    for (auto& action : fields.at("actions").get<picojson::array>())
      for (const char* key : {"time_of_last_backup", "time_of_last_full_backup", "backups_since_full_source"})
        action.get<picojson::object>().erase(key);
    if (!domain::OwnedSchedule::Load(json, &result.schedule))
      throw std::invalid_argument("runtime fields");
  }
  for (const auto& event : result.schedule.definition().children("events")) {
    int64_t minute = -1;
    if (previous) {
      const auto& events = previous->schedule.definition().children("events");
      for (size_t i = 0; i < events.size(); ++i)
        if (EventKey(events[i]) == EventKey(event))
          minute = std::max(minute, previous->event_minutes[i]);
    } else {
      const auto persisted = picojson::getInt64(event.fields(), "last_activation_time", 0);
      if (persisted > 0)
        minute = persisted;
    }
    result.event_minutes.push_back(minute);
  }
  if (previous) {
    auto json = result.schedule.Save();
    auto& events = json.at("definition").get<picojson::object>().at("events").get<picojson::array>();
    for (size_t i = 0; i < events.size(); ++i) {
      auto& fields = events[i].get<picojson::object>();
      fields.erase("last_activation_time");
      if (result.event_minutes[i] >= 0)
        fields["last_activation_time"] = picojson::value(result.event_minutes[i]);
    }
    if (!domain::OwnedSchedule::Load(json, &result.schedule))
      throw std::invalid_argument("event activation merge");
    JobRecord progress;
    progress.snapshot = previous->schedule;
    for (const auto& action : previous->schedule.definition().children("actions")) {
      progress.result.actions.push_back({true});
      picojson::object fields;
      for (const char* key : {"time_of_last_backup", "time_of_last_full_backup", "backups_since_full_source"}) {
        const auto found = action.fields().find(key);
        if (found != action.fields().end())
          fields.emplace(*found);
      }
      progress.result.progress.push_back(std::move(fields));
    }
    if (!ApplyProgress(progress, &result))
      throw std::invalid_argument("runtime progress merge");
  }
  return result;
}

bool HasPending(const CoordinatorState& state, const std::string& id, size_t index, int64_t minute) {
  return std::any_of(state.pending.begin(), state.pending.end(), [&](const PendingTrigger& trigger) {
    return trigger.schedule_id == id && trigger.event_index == static_cast<int64_t>(index) && trigger.minute == minute;
  });
}
}  // namespace

class Coordinator::Call {
 public:

  explicit Call(Coordinator& owner) : owner_(owner), accepted_(owner.OnThread() && !owner.busy_) {
    if (accepted_)
      owner_.busy_ = true;
  }

  ~Call() {
    if (accepted_)
      owner_.busy_ = false;
  }

  explicit operator bool() const {
    return accepted_;
  }

 private:

  Coordinator& owner_;
  bool accepted_;
};

Coordinator::Coordinator(
    CoordinatorStore& store, WorkerHost& host, Clock& clock, DeviceProvider& devices, std::function<std::string()> id_source)
    : store_(store), host_(host), clock_(clock), devices_(devices), id_source_(std::move(id_source)), thread_(std::this_thread::get_id()) {
}

Coordinator::~Coordinator() {
  try {
    Stop();
  } catch (...) {}
  for (auto& pair : workers_) {
    try {
      pair.second->Cancel();
      pair.second->Join();
    } catch (...) {}
  }
}

bool Coordinator::OnThread() const {
  return thread_ == std::this_thread::get_id();
}

bool Coordinator::Commit(CoordinatorState candidate) {
  if (state_.sequence >= INT64_MAX) {
    faulted_ = true;
    return false;
  }
  candidate.sequence = state_.sequence + 1;
  AppendChanges(&candidate, state_, pending_receipt_, clock_.Minute());
  if (pending_receipt_)
    candidate.receipts.push_back(*pending_receipt_);
  const auto result = store_.Commit(candidate);
  if (result.committed)
    state_ = std::move(candidate);
  if (!result.success && result.committed) {
    faulted_ = true;
    for (auto& pair : workers_)
      pair.second->Cancel();
  }
  return result.success;
}

bool Coordinator::Start() {
  Call call(*this);
  if (!call || running_ || faulted_ || !store_.Open(&state_))
    return false;
  auto recovered = state_;
  bool interrupted = recovered.request_epoch.empty();
  if (recovered.request_epoch.empty())
    recovered.request_epoch = NewId();
  for (auto& pair : recovered.jobs)
    if (pair.second.status == JobStatus::accepted) {
      try {
        auto worker = host_.Recover(pair.second, store_.lease_path());
        if (worker) {
          const auto owned = workers_.emplace(pair.first, std::move(worker)).first;
          owned->second->Cancel();
          owned->second->Join();
        }
      } catch (...) {
        faulted_ = true;
        return false;
      }
      pair.second.status = JobStatus::interrupted;
      pair.second.result.error = ERROR_PROCESS_ABORTED;
      interrupted = true;
    }
  if ((interrupted || !state_.sequence) && !Commit(std::move(recovered)))
    return false;
  workers_.clear();
  running_ = true;
  return true;
}

bool Coordinator::Stop() {
  Call call(*this);
  if (!call)
    return false;
  running_ = false;
  for (auto& pair : workers_)
    pair.second->Cancel();
  return Collect(true) && workers_.empty() && !faulted_;
}

CoordinatorResult Coordinator::Put(const contracts::CallerIdentity& caller, const domain::OwnedSchedule& schedule, uint64_t expected) {
  Call call(*this);
  if (!call)
    return CoordinatorResult::busy;
  if (!running())
    return CoordinatorResult::unavailable;
  domain::OwnedSchedule checked;
  if (!domain::OwnedSchedule::Load(schedule.Save(), &checked))
    return CoordinatorResult::invalid;
  if (!contracts::CanAccess(caller, checked.identity(), contracts::Operation::update))
    return CoordinatorResult::not_found;
  const auto found = state_.schedules.find(checked.identity().schedule_id);
  if (found == state_.schedules.end()) {
    if (expected || checked.identity().revision != 1 || state_.schedules.size() >= kMaximumSchedules)
      return CoordinatorResult::conflict;
    for (const auto& pair : state_.jobs)
      if (pair.second.snapshot.identity().schedule_id == checked.identity().schedule_id)
        return CoordinatorResult::conflict;
  } else {
    auto updated = found->second.schedule;
    const auto result = updated.Update(caller, checked, expected);
    if (result == contracts::Result::not_found)
      return CoordinatorResult::not_found;
    if (result != contracts::Result::ok)
      return CoordinatorResult::conflict;
    checked = std::move(updated);
  }
  try {
    if (Active(checked) && !host_.Ready(checked.identity().owner_sid))
      return CoordinatorResult::unavailable;
    auto candidate = state_;
    candidate.schedules[checked.identity().schedule_id] = UpdatedState(checked, found == state_.schedules.end() ? nullptr : &found->second);
    DiscardPending(&candidate, checked.identity().schedule_id);
    return Commit(std::move(candidate)) ? CoordinatorResult::ok : CoordinatorResult::unavailable;
  } catch (const std::exception&) {
    return CoordinatorResult::unavailable;
  }
}

CoordinatorResult Coordinator::Remove(const contracts::CallerIdentity& caller, const std::string& id, uint64_t expected) {
  Call call(*this);
  if (!call)
    return CoordinatorResult::busy;
  if (!running())
    return CoordinatorResult::unavailable;
  const auto found = state_.schedules.find(id);
  if (found == state_.schedules.end() || !contracts::CanAccess(caller, found->second.schedule.identity(), contracts::Operation::remove))
    return CoordinatorResult::not_found;
  if (found->second.schedule.identity().revision != expected)
    return CoordinatorResult::conflict;
  auto candidate = state_;
  candidate.schedules.erase(id);
  DiscardPending(&candidate, id);
  return Commit(std::move(candidate)) ? CoordinatorResult::ok : CoordinatorResult::unavailable;
}

CoordinatorResult Coordinator::Run(const contracts::CallerIdentity& caller, const std::string& id) {
  Call call(*this);
  if (!call)
    return CoordinatorResult::busy;
  if (!running())
    return CoordinatorResult::unavailable;
  const auto found = state_.schedules.find(id);
  if (found == state_.schedules.end() || !contracts::CanAccess(caller, found->second.schedule.identity(), contracts::Operation::run))
    return CoordinatorResult::not_found;
  const auto minute = clock_.Minute();
  if (!Active(found->second.schedule) || !ValidMinute(minute))
    return CoordinatorResult::invalid;
  if (state_.pending.size() >= kMaximumPending ||
      std::any_of(state_.pending.begin(), state_.pending.end(), [&](const PendingTrigger& trigger) {
        return trigger.schedule_id == id && trigger.event_index == -1;
      }))
    return CoordinatorResult::busy;
  auto candidate = state_;
  candidate.pending.push_back({id, found->second.schedule.identity().revision, -1, minute, {}});
  return Commit(std::move(candidate)) ? CoordinatorResult::ok : CoordinatorResult::unavailable;
}

CoordinatorResult Coordinator::Cancel(const contracts::CallerIdentity& caller, const std::string& id) {
  Call call(*this);
  if (!call)
    return CoordinatorResult::busy;
  if (!running())
    return CoordinatorResult::unavailable;
  const auto found = state_.jobs.find(id);
  if (found == state_.jobs.end() || !contracts::CanAccess(caller, found->second.snapshot.identity(), contracts::Operation::cancel))
    return CoordinatorResult::not_found;
  const auto worker = workers_.find(id);
  if (worker != workers_.end()) {
    auto candidate = state_;
    candidate.jobs.at(id).cancel_requested = true;
    if (!Commit(std::move(candidate)))
      return CoordinatorResult::unavailable;
    worker->second->Cancel();
  }
  return CoordinatorResult::ok;
}

std::vector<domain::OwnedSchedule> Coordinator::Schedules(const contracts::CallerIdentity& caller) const {
  std::vector<domain::OwnedSchedule> result;
  if (!OnThread())
    return result;
  for (const auto& pair : state_.schedules)
    if (contracts::CanAccess(caller, pair.second.schedule.identity(), contracts::Operation::read))
      result.push_back(pair.second.schedule);
  return result;
}

std::vector<JobRecord> Coordinator::Jobs(const contracts::CallerIdentity& caller) const {
  std::vector<JobRecord> result;
  if (!OnThread())
    return result;
  for (const auto& pair : state_.jobs)
    if (contracts::CanAccess(caller, pair.second.snapshot.identity(), contracts::Operation::history))
      result.push_back(pair.second);
  return result;
}

bool Coordinator::AdmitPower(const std::string& job_id, size_t index) {
  Call call(*this);
  if (!call || !running())
    return false;
  const auto found = state_.jobs.find(job_id);
  if (found == state_.jobs.end() || found->second.status != JobStatus::accepted || found->second.cancel_requested ||
      !workers_.count(job_id) || index >= found->second.snapshot.action_ids().size() ||
      found->second.snapshot.definition().children("actions")[index].kind() != domain::Kind::power)
    return false;
  const auto& id = found->second.snapshot.action_ids()[index];
  if (std::find(found->second.power_intents.begin(), found->second.power_intents.end(), id) != found->second.power_intents.end())
    return false;
  auto candidate = state_;
  candidate.jobs.at(job_id).power_intents.push_back(id);
  return Commit(std::move(candidate));
}

bool Coordinator::Capture() {
  const auto minute = clock_.Minute();
  if (!ValidMinute(minute))
    return false;
  std::vector<DeviceSignal> signals;
  const bool notification = devices_.Peek(&signals);
  std::vector<PendingTrigger> captured;
  for (const auto& pair : state_.schedules) {
    const auto& entry = pair.second;
    if (!Active(entry.schedule))
      continue;
    const auto& events = entry.schedule.definition().children("events");
    for (size_t i = 0; i < events.size(); ++i) {
      const auto& event = events[i];
      if (event.kind() == domain::Kind::time_event && minute > entry.event_minutes[i] && !HasPending(state_, pair.first, i, minute) &&
          TimeMatches(event, minute))
        captured.push_back({pair.first, entry.schedule.identity().revision, static_cast<int64_t>(i), minute, {}});
    }
    // Legacy device dispatch selects the first matching event for each volume.
    for (const auto& signal : signals)
      for (size_t i = 0; i < events.size(); ++i)
        if (DeviceMatches(events[i], signal)) {
          captured.push_back({pair.first, entry.schedule.identity().revision, static_cast<int64_t>(i), minute, {signal.path}});
          break;
        }
  }
  if (state_.pending.size() + captured.size() > kMaximumPending)
    return false;
  if (!captured.empty()) {
    auto candidate = state_;
    candidate.pending.insert(candidate.pending.end(), captured.begin(), captured.end());
    if (!Commit(std::move(candidate)))
      return false;
  }
  if (notification)
    devices_.Acknowledge();
  return true;
}

bool Coordinator::Dispatch() {
  for (size_t index = 0; index < state_.pending.size() && workers_.size() < 4;) {
    const auto trigger = state_.pending[index];
    const auto schedule = state_.schedules.find(trigger.schedule_id);
    if (schedule == state_.schedules.end() || !Active(schedule->second.schedule))
      return false;
    bool same_schedule = false;
    for (const auto& worker : workers_)
      if (state_.jobs.at(worker.first).snapshot.identity().schedule_id == trigger.schedule_id)
        same_schedule = true;
    if (same_schedule) {
      ++index;
      continue;
    }
    JobRecord job;
    auto candidate = state_;
    if (!SetActivation(&candidate.schedules.at(trigger.schedule_id), trigger))
      return false;
    job.snapshot = candidate.schedules.at(trigger.schedule_id).schedule;
    job.trigger = trigger;
    std::unique_ptr<Worker> worker;
    try {
      if (!host_.Ready(job.snapshot.identity().owner_sid)) {
        ++index;
        continue;
      }
      job.job_id = id_source_();
      if (!contracts::IsStableId(job.job_id) || state_.jobs.count(job.job_id))
        return false;
      worker = host_.Prepare(job, store_.lease_path());
      if (!worker) {
        ++index;
        continue;
      }
    } catch (const std::exception&) {
      ++index;
      continue;
    }
    if (candidate.jobs.size() == kMaximumJobs) {
      const auto terminal = std::find_if(candidate.jobs.begin(), candidate.jobs.end(), [](const auto& pair) {
        return pair.second.status != JobStatus::accepted;
      });
      if (terminal == candidate.jobs.end())
        return false;
      candidate.jobs.erase(terminal);
    }
    candidate.jobs.emplace(job.job_id, job);
    candidate.pending.erase(candidate.pending.begin() + index);
    if (picojson::getBool(job.snapshot.definition().fields(), "delete_after_event", false)) {
      candidate.schedules.erase(trigger.schedule_id);
      DiscardPending(&candidate, trigger.schedule_id);
    }
    // Allocate worker ownership before publishing intent; an allocation failure
    // cannot strand a running worker outside the coordinator's shutdown set.
    const auto inserted = workers_.emplace(job.job_id, std::move(worker)).first;
    if (!Commit(std::move(candidate))) {
      workers_.erase(inserted);
      return false;
    }
    bool started = false;
    try {
      started = inserted->second->Start();
    } catch (...) {}
    if (!started) {
      inserted->second->Cancel();
      try {
        inserted->second->Join();
      } catch (...) {
        faulted_ = true;
        return false;
      }
      candidate = state_;
      auto& failed = candidate.jobs.at(job.job_id);
      failed.status = JobStatus::interrupted;
      failed.result.error = ERROR_PROCESS_ABORTED;
      if (!Commit(std::move(candidate)))
        return false;
      workers_.erase(inserted);
    }
  }
  return true;
}

bool Coordinator::Collect(bool stopping) {
  if (std::none_of(workers_.begin(), workers_.end(), [&](const auto& pair) {
        return stopping || pair.second->Finished();
      }))
    return true;
  auto candidate = state_;
  std::vector<std::string> joined;
  for (const auto& pair : workers_) {
    if (!stopping && !pair.second->Finished())
      continue;
    auto& job = candidate.jobs.at(pair.first);
    try {
      job.result = pair.second->Join();
    } catch (...) {
      faulted_ = true;
      return false;
    }
    job.status = job.result.success ? JobStatus::succeeded : (job.result.cancelled ? JobStatus::cancelled : JobStatus::failed);
    if (!job.result.success && !job.result.error)
      job.result.error = ERROR_GEN_FAILURE;
    std::string json;
    CoordinatorState checked;
    if (!SaveState(candidate, &json) || !LoadState(json, &checked)) {
      job.result = {};
      job.result.error = ERROR_INVALID_DATA;
      job.status = JobStatus::failed;
    } else
      job.result = checked.jobs.at(pair.first).result;
    const auto found = candidate.schedules.find(job.snapshot.identity().schedule_id);
    if (found != candidate.schedules.end() && !ApplyProgress(job, &found->second)) {
      job.result = {};
      job.result.error = ERROR_INVALID_DATA;
      job.status = JobStatus::failed;
    }
    joined.push_back(pair.first);
  }
  if (joined.empty())
    return true;
  if (!Commit(std::move(candidate)))
    return false;
  for (const auto& id : joined)
    workers_.erase(id);
  return true;
}

bool Coordinator::Pump() {
  Call call(*this);
  if (!call || !running())
    return false;
  if (!Collect(false))
    return false;
  const bool captured = Capture();
  if (!running())
    return false;
  // Backpressure or an unpublished capture failure must not strand already
  // durable pending work. An uncertain commit instead suspends all dispatch.
  const bool dispatched = Dispatch();
  return captured && dispatched;
}
}  // namespace service
}  // namespace backup
