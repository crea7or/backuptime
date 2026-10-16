#include "stdafx.h"

#include "coordinator_state.h"

#include <objbase.h>

#include <algorithm>
#include <limits>
#include <set>
#include <stdexcept>

#include "../picojson_utils.h"

namespace backup {
namespace service {
namespace {
using Object = picojson::object;
using Array = picojson::array;
using Value = picojson::value;

template <typename T>
const T& As(const Value& value) {
  if (!value.is<T>())
    throw std::invalid_argument("JSON type");
  return value.get<T>();
}

bool Keys(const Object& object, std::initializer_list<const char*> keys) {
  if (object.size() != keys.size())
    return false;
  return std::all_of(keys.begin(), keys.end(), [&](const char* key) {
    return object.count(key) == 1;
  });
}

int64_t Integer(const Object& object, const char* key, int64_t low, int64_t high) {
  const auto& value = object.at(key);
  if (!value.is<int64_t>() || value.get<int64_t>() < low || value.get<int64_t>() > high)
    throw std::invalid_argument("integer");
  return value.get<int64_t>();
}

std::string String(const Object& object, const char* key) {
  const auto& text = As<std::string>(object.at(key));
  if (text.size() > 32768 || Utf8(Wide(text)) != text)
    throw std::invalid_argument("text");
  return text;
}

Value Number(uint64_t value) {
  if (value > INT64_MAX)
    throw std::invalid_argument("integer overflow");
  return Value(static_cast<int64_t>(value));
}

Value SaveTrigger(const PendingTrigger& trigger) {
  return Value(Object{{"schedule_id", Value(trigger.schedule_id)},
                      {"revision", Number(trigger.revision)},
                      {"event_index", Value(trigger.event_index)},
                      {"minute", Value(trigger.minute)},
                      {"device", Value(Utf8(trigger.context.device_path))}});
}

PendingTrigger LoadTrigger(const Value& value, const domain::OwnedSchedule& schedule) {
  const auto& object = As<Object>(value);
  if (!Keys(object, {"schedule_id", "revision", "event_index", "minute", "device"}))
    throw std::invalid_argument("trigger");
  PendingTrigger trigger;
  trigger.schedule_id = String(object, "schedule_id");
  trigger.revision = Integer(object, "revision", 1, INT64_MAX);
  trigger.event_index = Integer(object, "event_index", -1, INT64_MAX);
  trigger.minute = Integer(object, "minute", 0, 538572959);
  trigger.context.device_path = Wide(String(object, "device"));
  if (trigger.schedule_id != schedule.identity().schedule_id || trigger.revision != schedule.identity().revision ||
      (trigger.event_index >= 0 && static_cast<uint64_t>(trigger.event_index) >= schedule.definition().children("events").size()))
    throw std::invalid_argument("trigger binding");
  const auto& path = trigger.context.device_path;
  if (!path.empty() && (path.size() != 3 || path[0] < L'A' || path[0] > L'Z' || path[1] != L':' || path[2] != L'\\'))
    throw std::invalid_argument("device root");
  return trigger;
}

Value SaveResult(const engine::JobResult& result) {
  Array actions, progress;
  for (const auto& action : result.actions)
    actions.emplace_back(Object{{"success", Value(action.success)},
                                {"error", Number(action.error)},
                                {"attributes", Number(action.path_attributes)},
                                {"stage", Value(Utf8(action.stage))},
                                {"path", Value(Utf8(action.path))}});
  for (const auto& fields : result.progress) {
    Object selected;
    for (const char* key : {"time_of_last_backup", "time_of_last_full_backup", "backups_since_full_source"}) {
      const auto found = fields.find(key);
      if (found != fields.end())
        selected.emplace(*found);
    }
    progress.emplace_back(selected);
  }
  return Value(Object{{"success", Value(result.success)},
                      {"cancelled", Value(result.cancelled)},
                      {"reporting_failed", Value(result.reporting_failed)},
                      {"error", Number(result.error)},
                      {"actions", Value(actions)},
                      {"progress", Value(progress)}});
}

engine::JobResult LoadResult(const Value& value, const domain::OwnedSchedule& snapshot) {
  const auto& object = As<Object>(value);
  if (!Keys(object, {"success", "cancelled", "reporting_failed", "error", "actions", "progress"}))
    throw std::invalid_argument("result");
  engine::JobResult result;
  result.success = As<bool>(object.at("success"));
  result.cancelled = As<bool>(object.at("cancelled"));
  result.reporting_failed = As<bool>(object.at("reporting_failed"));
  result.error = static_cast<DWORD>(Integer(object, "error", 0, MAXDWORD));
  const auto count = snapshot.definition().children("actions").size();
  for (const auto& action : As<Array>(object.at("actions"))) {
    const auto& fields = As<Object>(action);
    if (!Keys(fields, {"success", "error", "attributes", "stage", "path"}))
      throw std::invalid_argument("action result");
    engine::ActionResult item;
    item.success = As<bool>(fields.at("success"));
    item.error = static_cast<DWORD>(Integer(fields, "error", 0, MAXDWORD));
    item.path_attributes = static_cast<DWORD>(Integer(fields, "attributes", 0, MAXDWORD));
    item.stage = Wide(String(fields, "stage"));
    item.path = Wide(String(fields, "path"));
    if ((!result.actions.empty() && !result.actions.back().success) || (item.success && item.error))
      throw std::invalid_argument("action chain result");
    result.actions.push_back(std::move(item));
  }
  for (const auto& fields : As<Array>(object.at("progress"))) {
    const auto& progress = As<Object>(fields);
    if (progress.size() > 3 || !domain::ValidateFields(progress))
      throw std::invalid_argument("progress");
    for (const auto& field : progress)
      if (field.first != "time_of_last_backup" && field.first != "time_of_last_full_backup" && field.first != "backups_since_full_source")
        throw std::invalid_argument("progress field");
    result.progress.push_back(progress);
  }
  if (result.actions.size() > count || (!result.progress.empty() && result.progress.size() != count) ||
      (result.success &&
       (result.cancelled || result.error || result.actions.size() != count || (!result.actions.empty() && !result.actions.back().success))))
    throw std::invalid_argument("result count");
  return result;
}

bool SafeDepth(const std::string& json) {
  size_t depth = 0;
  bool quoted = false, escaped = false;
  for (char c : json) {
    if (quoted) {
      if (escaped)
        escaped = false;
      else if (c == '\\')
        escaped = true;
      else if (c == '"')
        quoted = false;
    } else if (c == '"')
      quoted = true;
    else if (c == '{' || c == '[') {
      if (++depth > 32)
        return false;
    } else if (c == '}' || c == ']') {
      if (depth == 0)
        return false;
      --depth;
    }
  }
  return !quoted && depth == 0;
}

bool ReplaceDefinition(domain::OwnedSchedule* schedule, const domain::Definition& definition) {
  auto json = schedule->Save();
  json["definition"] = Value(definition.Save());
  return domain::OwnedSchedule::Load(json, schedule);
}
}  // namespace

std::string Utf8(const std::wstring& text) {
  if (text.empty())
    return {};
  if (text.size() > INT_MAX)
    throw std::invalid_argument("UTF16 size");
  const int count =
      WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, text.data(), static_cast<int>(text.size()), nullptr, 0, nullptr, nullptr);
  if (!count)
    throw std::invalid_argument("UTF16");
  std::string result(count, '\0');
  if (!WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, text.data(), static_cast<int>(text.size()), &result[0], count, nullptr, nullptr))
    throw std::invalid_argument("UTF16");
  return result;
}

std::wstring Wide(const std::string& text) {
  if (text.empty())
    return {};
  if (text.size() > INT_MAX || text.find('\0') != std::string::npos)
    throw std::invalid_argument("UTF8 size");
  const int count = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text.data(), static_cast<int>(text.size()), nullptr, 0);
  if (!count)
    throw std::invalid_argument("UTF8");
  std::wstring result(count, L'\0');
  if (!MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text.data(), static_cast<int>(text.size()), &result[0], count))
    throw std::invalid_argument("UTF8");
  return result;
}

std::string NewId() {
  GUID id;
  wchar_t text[40] = {};
  if (FAILED(CoCreateGuid(&id)) || !StringFromGUID2(id, text, 40))
    throw std::runtime_error("GUID");
  std::wstring result(text + 1, 36);
  for (auto& c : result)
    if (c >= L'A' && c <= L'F')
      c += L'a' - L'A';
  return Utf8(result);
}

bool ValidMinute(int64_t minute) {
  return minute >= 0 && minute <= 538572959;
}

bool SaveState(const CoordinatorState& state, std::string* json) {
  try {
    if (!json || state.schedules.size() > kMaximumSchedules || state.pending.size() > kMaximumPending || state.jobs.size() > kMaximumJobs)
      return false;
    Array schedules, pending, jobs;
    for (const auto& pair : state.schedules) {
      if (pair.first != pair.second.schedule.identity().schedule_id)
        return false;
      Array minutes;
      for (auto minute : pair.second.event_minutes)
        minutes.emplace_back(minute);
      schedules.emplace_back(Object{{"schedule", Value(pair.second.schedule.Save())}, {"event_minutes", Value(minutes)}});
    }
    for (const auto& trigger : state.pending)
      pending.push_back(SaveTrigger(trigger));
    for (const auto& pair : state.jobs) {
      const auto& job = pair.second;
      if (pair.first != job.job_id)
        return false;
      jobs.emplace_back(Object{{"job_id", Value(job.job_id)},
                               {"snapshot", Value(job.snapshot.Save())},
                               {"trigger", SaveTrigger(job.trigger)},
                               {"status", Value(static_cast<int64_t>(job.status))},
                               {"cancel_requested", Value(job.cancel_requested)},
                               {"result", SaveResult(job.result)},
                               {"power_intents", Value(Array{})}});
      for (const auto& id : job.power_intents)
        jobs.back().get<Object>().at("power_intents").get<Array>().emplace_back(id);
    }
    *json = Value(Object{{"schema_version", Value(int64_t{3})},
                         {"sequence", Number(state.sequence)},
                         {"schedules", Value(schedules)},
                         {"pending", Value(pending)},
                         {"jobs", Value(jobs)},
                         {"ipc", SaveIpcState(state)}})
                .serialize();
    return true;
  } catch (const std::exception&) {
    return false;
  }
}

bool LoadState(const std::string& json, CoordinatorState* state) {
  try {
    if (!state || json.empty() || json.size() > 16 * 1024 * 1024 || !SafeDepth(json))
      return false;
    Value value;
    std::string error;
    const auto end = picojson::parse(value, json.begin(), json.end(), &error);
    if (!error.empty() || std::any_of(end, json.end(), [](char c) {
          return c != ' ' && c != '\t' && c != '\r' && c != '\n';
        }))
      return false;
    const auto& root = As<Object>(value);
    const auto version = Integer(root, "schema_version", 1, 3);
    if (!(version == 1 ? Keys(root, {"schema_version", "sequence", "schedules", "pending", "jobs"})
                       : Keys(root, {"schema_version", "sequence", "schedules", "pending", "jobs", "ipc"})))
      return false;
    CoordinatorState candidate;
    candidate.request_epoch.clear();
    if (version >= 2 && !LoadIpcState(root.at("ipc"), &candidate))
      return false;
    candidate.sequence = Integer(root, "sequence", 0, INT64_MAX);
    const auto& schedules = As<Array>(root.at("schedules"));
    const auto& pending = As<Array>(root.at("pending"));
    const auto& jobs = As<Array>(root.at("jobs"));
    if (schedules.size() > kMaximumSchedules || pending.size() > kMaximumPending || jobs.size() > kMaximumJobs)
      return false;
    for (const auto& entry : schedules) {
      const auto& object = As<Object>(entry);
      ScheduleState item;
      if (!Keys(object, {"schedule", "event_minutes"}) || !domain::OwnedSchedule::Load(As<Object>(object.at("schedule")), &item.schedule))
        return false;
      for (const auto& minute : As<Array>(object.at("event_minutes"))) {
        if (!minute.is<int64_t>() || minute.get<int64_t>() < -1 || minute.get<int64_t>() > 538572959)
          return false;
        item.event_minutes.push_back(minute.get<int64_t>());
      }
      if (item.event_minutes.size() != item.schedule.definition().children("events").size() ||
          !candidate.schedules.emplace(item.schedule.identity().schedule_id, item).second)
        return false;
    }
    for (const auto& trigger : pending) {
      const auto& id = As<std::string>(As<Object>(trigger).at("schedule_id"));
      const auto found = candidate.schedules.find(id);
      if (found == candidate.schedules.end())
        return false;
      candidate.pending.push_back(LoadTrigger(trigger, found->second.schedule));
    }
    size_t accepted = 0;
    std::set<std::string> accepted_schedules;
    for (const auto& entry : jobs) {
      const auto& object = As<Object>(entry);
      if (!(version < 3 ? Keys(object, {"job_id", "snapshot", "trigger", "status", "cancel_requested", "result"})
                        : Keys(object, {"job_id", "snapshot", "trigger", "status", "cancel_requested", "result", "power_intents"})))
        return false;
      JobRecord job;
      job.job_id = String(object, "job_id");
      if (!contracts::IsStableId(job.job_id) || !domain::OwnedSchedule::Load(As<Object>(object.at("snapshot")), &job.snapshot))
        return false;
      job.trigger = LoadTrigger(object.at("trigger"), job.snapshot);
      job.status = static_cast<JobStatus>(Integer(object, "status", 0, static_cast<int64_t>(JobStatus::interrupted)));
      job.cancel_requested = As<bool>(object.at("cancel_requested"));
      job.result = LoadResult(object.at("result"), job.snapshot);
      if (version >= 3) {
        std::set<std::string> seen;
        for (const auto& intent : As<Array>(object.at("power_intents"))) {
          const auto& id = As<std::string>(intent);
          const auto& ids = job.snapshot.action_ids();
          const auto action = std::find(ids.begin(), ids.end(), id);
          if (action == ids.end() || !seen.insert(id).second ||
              job.snapshot.definition().children("actions")[action - ids.begin()].kind() != domain::Kind::power)
            return false;
          job.power_intents.push_back(id);
        }
      }

      if (job.status == JobStatus::accepted) {
        if (++accepted > 4 || !accepted_schedules.insert(job.snapshot.identity().schedule_id).second || !job.result.actions.empty() ||
            job.result.success || job.result.error || !job.result.progress.empty())
          return false;
      } else if ((job.status == JobStatus::succeeded) != job.result.success || (job.status == JobStatus::cancelled) != job.result.cancelled)
        return false;
      if (!candidate.jobs.emplace(job.job_id, std::move(job)).second)
        return false;
    }
    *state = std::move(candidate);
    return true;
  } catch (const std::exception&) {
    return false;
  }
}

picojson::value EncodeJob(const JobRecord& job) {
  CoordinatorState state;
  state.jobs.emplace(job.job_id, job);
  std::string bytes;
  picojson::value value;
  if (!SaveState(state, &bytes) || !picojson::parse(value, bytes).empty())
    throw std::invalid_argument("job encoding");
  return value.get<Object>().at("jobs").get<Array>().at(0);
}

bool DecodeJob(const picojson::value& value, JobRecord* job) {
  if (!job)
    return false;
  CoordinatorState state;
  std::string bytes;
  picojson::value envelope;
  if (!SaveState(state, &bytes) || !picojson::parse(envelope, bytes).empty())
    return false;
  envelope.get<Object>()["jobs"] = picojson::value(Array{value});
  if (!LoadState(envelope.serialize(), &state) || state.jobs.size() != 1)
    return false;
  *job = state.jobs.begin()->second;
  return true;
}

bool SetActivation(ScheduleState* state, const PendingTrigger& trigger) {
  auto definition = state->schedule.definition();
  if (!definition.SetField("last_activation_time", Value(trigger.minute)))
    return false;
  if (trigger.event_index >= 0) {
    const size_t index = static_cast<size_t>(trigger.event_index);
    auto events = definition.children("events");
    if (index >= events.size() || !events[index].SetField("last_activation_time", Value(trigger.minute)) ||
        !definition.ReplaceChildren("events", events))
      return false;
    state->event_minutes[index] = trigger.minute;
  }
  return ReplaceDefinition(&state->schedule, definition);
}

bool ApplyProgress(const JobRecord& job, ScheduleState* state) {
  if (job.snapshot.identity().owner_sid != state->schedule.identity().owner_sid)
    return false;
  auto definition = state->schedule.definition();
  auto actions = definition.children("actions");
  const auto& ids = state->schedule.action_ids();
  const auto& previous = job.snapshot.definition().children("actions");
  if (job.result.progress.empty())
    return true;
  if (job.result.progress.size() != previous.size())
    return false;
  for (size_t i = 0; i < job.result.actions.size(); ++i) {
    if (!job.result.actions[i].success || (previous[i].kind() != domain::Kind::copy && previous[i].kind() != domain::Kind::sync &&
                                           previous[i].kind() != domain::Kind::archive))
      continue;
    const auto found = std::find(ids.begin(), ids.end(), job.snapshot.action_ids()[i]);
    if (found == ids.end())
      continue;
    const size_t index = static_cast<size_t>(found - ids.begin());
    if (actions[index].kind() != previous[i].kind())
      continue;
    for (const auto& field : job.result.progress[i])
      if (!actions[index].SetField(field.first, field.second))
        return false;
  }
  return definition.ReplaceChildren("actions", actions) && ReplaceDefinition(&state->schedule, definition);
}
}  // namespace service
}  // namespace backup
