#include "stdafx.h"

#include "ipc_dispatcher.h"

#include <bcrypt.h>

#include <algorithm>
#include <stdexcept>

#include "../contracts/build_identity.h"

namespace backup {
namespace service {
namespace {
using Command = contracts::Command;
using Status = contracts::Status;
using Request = contracts::Request;
using Response = contracts::Response;
using Object = picojson::object;
using Array = picojson::array;
using Value = picojson::value;

template <typename T>
const T& As(const Value& value) {
  if (!value.is<T>())
    throw std::invalid_argument("request type");
  return value.get<T>();
}

void Fields(const Object& body, std::initializer_list<const char*> required, std::initializer_list<const char*> optional = {}) {
  for (auto name : required)
    if (!body.count(name))
      throw std::invalid_argument("missing field");
  for (const auto& field : body)
    if (std::find(required.begin(), required.end(), field.first) == required.end() &&
        std::find(optional.begin(), optional.end(), field.first) == optional.end())
      throw std::invalid_argument("unknown field");
}

std::string Text(const Object& body, const char* name, bool optional = false) {
  const auto found = body.find(name);
  if (found == body.end() && optional)
    return {};
  if (found == body.end())
    throw std::invalid_argument("missing string");
  return As<std::string>(found->second);
}

std::string Id(const Object& body, const char* name, bool optional = false) {
  const auto value = Text(body, name, optional);
  if ((!value.empty() || !optional) && !contracts::IsStableId(value))
    throw std::invalid_argument("id");
  return value;
}

int64_t Number(const Object& body, const char* name, int64_t fallback, int64_t low, int64_t high) {
  const auto found = body.find(name);
  const auto number = found == body.end() ? fallback : As<int64_t>(found->second);
  if (number < low || number > high)
    throw std::invalid_argument("number");
  return number;
}

std::string Owner(const Object& body, const contracts::CallerIdentity& caller) {
  const auto owner = Text(body, "owner_sid", true);
  if (!owner.empty() && !contracts::IsOwnerSid(owner))
    throw std::invalid_argument("owner");
  if (!owner.empty() && !caller.elevated_administrator && owner != caller.sid)
    throw Status::not_found;
  return owner;
}

bool SameCaller(const contracts::CallerIdentity& left, const contracts::CallerIdentity& right) {
  return left.sid == right.sid && left.elevated_administrator == right.elevated_administrator;
}

Value JobValue(const JobRecord& job) {
  Array actions;
  for (size_t i = 0; i < job.result.actions.size(); ++i) {
    const auto& action = job.result.actions[i];
    actions.emplace_back(Object{{"action_id", Value(job.snapshot.action_ids()[i])},
                                {"success", Value(action.success)},
                                {"error", Value(int64_t(action.error))},
                                {"stage", Value(Utf8(action.stage))},
                                {"path", Value(Utf8(action.path))},
                                {"attributes", Value(int64_t(action.path_attributes))}});
  }
  return Value(Object{{"id", Value(job.job_id)},
                      {"schedule", Value(job.snapshot.Save())},
                      {"status", Value(static_cast<int64_t>(job.status))},
                      {"cancel_requested", Value(job.cancel_requested)},
                      {"error", Value(int64_t(job.result.error))},
                      {"actions", Value(actions)},
                      {"reporting_failed", Value(job.result.reporting_failed)},
                      {"minute", Value(job.trigger.minute)}});
}

bool Subject(const Coordinator& coordinator, const contracts::CallerIdentity& caller, const std::string& id, const std::string& owner) {
  if (id.empty())
    return true;
  for (const auto& schedule : coordinator.Schedules(caller))
    if (schedule.identity().schedule_id == id && (owner.empty() || schedule.identity().owner_sid == owner))
      return true;
  for (const auto& job : coordinator.Jobs(caller))
    if ((job.job_id == id || job.snapshot.identity().schedule_id == id) && (owner.empty() || job.snapshot.identity().owner_sid == owner))
      return true;
  for (const auto& change : coordinator.Journal(caller).changes)
    if (change.subject_id == id && (owner.empty() || change.owner_sid == owner))
      return true;
  return false;
}
}  // namespace

std::string RequestDigest(const contracts::Request& request) {
  const auto bytes = contracts::Serialize(request);
  if (bytes.size() > contracts::kMaximumFrame)
    throw std::invalid_argument("digest size");
  BCRYPT_ALG_HANDLE algorithm = nullptr;
  BCRYPT_HASH_HANDLE hash = nullptr;

  struct Cleanup {
    BCRYPT_ALG_HANDLE& algorithm;
    BCRYPT_HASH_HANDLE& hash;

    ~Cleanup() {
      if (hash)
        BCryptDestroyHash(hash);
      if (algorithm)
        BCryptCloseAlgorithmProvider(algorithm, 0);
    }
  } cleanup{algorithm, hash};

  unsigned char digest[32] = {};
  if (BCryptOpenAlgorithmProvider(&algorithm, BCRYPT_SHA256_ALGORITHM, nullptr, 0) < 0 ||
      BCryptCreateHash(algorithm, &hash, nullptr, 0, nullptr, 0, 0) < 0 ||
      BCryptHashData(hash, reinterpret_cast<PUCHAR>(const_cast<char*>(bytes.data())), static_cast<ULONG>(bytes.size()), 0) < 0 ||
      BCryptFinishHash(hash, digest, sizeof(digest), 0) < 0)
    throw std::runtime_error("request digest");
  const char hex[] = "0123456789abcdef";
  std::string result;
  for (auto byte : digest) {
    result += hex[byte >> 4];
    result += hex[byte & 15];
  }
  return result;
}

IpcDispatcher::IpcDispatcher(Coordinator& coordinator, std::function<uint64_t()> milliseconds)
    : coordinator_(coordinator), milliseconds_(std::move(milliseconds)) {
}

void IpcDispatcher::Expire() {
  const auto now = milliseconds_();
  for (auto i = snapshots_.begin(); i != snapshots_.end();)
    if (i->second.expires <= now)
      i = snapshots_.erase(i);
    else
      ++i;
  for (auto i = subscriptions_.begin(); i != subscriptions_.end();)
    if (i->second.expires <= now)
      i = subscriptions_.erase(i);
    else
      ++i;
}

Response IpcDispatcher::Handle(const contracts::CallerIdentity& caller, const std::string& bytes) {
  Request request;
  Response response;
  try {
    Expire();
    response.status = contracts::ParseRequest(bytes, &request);
    response.request_id = request.request_id;
    if (response.status != Status::ok)
      return response;
    if (!contracts::IsOwnerSid(caller.sid)) {
      response.status = Status::not_found;
      return response;
    }
    if (!coordinator_.running()) {
      response.status = Status::unavailable;
      return response;
    }
    if (request.command == Command::hello) {
      Fields(request.body, {});
      response.body = {{"epoch", Value(coordinator_.RequestEpoch())},
                       {"build", Value(contracts::BuildIdentity())},
                       {"owner_sid", Value(caller.sid)},
                       {"administrator", Value(caller.elevated_administrator)},
                       {"maximum_frame", Value(int64_t(contracts::kMaximumFrame))}};
      if (owner_status_)
        response.body["owner_status"] = Value(owner_status_(caller.sid));
    } else if (contracts::IsMutation(request.command)) {
      Mutation mutation;
      mutation.command = request.command;
      mutation.key = {request.request_id, Id(request.body, "epoch"), RequestDigest(request)};
      if (request.command == Command::import_configuration) {
        Fields(request.body, {"epoch", "owner_sid", "confirm_owner", "source_sha256", "legacy"});
        mutation.owner_sid = Text(request.body, "owner_sid");
        mutation.owner_confirmed = As<bool>(request.body.at("confirm_owner"));
        mutation.source_sha256 = Text(request.body, "source_sha256");
        if (!ParseLegacy(As<Object>(request.body.at("legacy")), &mutation.legacy))
          throw std::invalid_argument("legacy configuration");
      } else if (request.command == Command::create || request.command == Command::create_for_owner) {
        if (request.command == Command::create)
          Fields(request.body, {"epoch", "definition"});
        else
          Fields(request.body, {"epoch", "definition", "owner_sid"});
        if (!domain::Definition::Load(As<Object>(request.body.at("definition")), &mutation.definition) ||
            mutation.definition.kind() != domain::Kind::schedule)
          throw std::invalid_argument("definition");
        if (request.command == Command::create_for_owner)
          mutation.owner_sid = Text(request.body, "owner_sid");
      } else {
        if (request.command == Command::update)
          Fields(request.body, {"epoch", "id", "expected_revision", "definition", "action_ids"});
        else if (request.command == Command::remove)
          Fields(request.body, {"epoch", "id", "expected_revision"});
        else
          Fields(request.body, {"epoch", "id"});
        mutation.id = Id(request.body, "id");
        if (request.command == Command::update || request.command == Command::remove)
          mutation.expected_revision = static_cast<uint64_t>(Number(request.body, "expected_revision", 0, 1, INT64_MAX));
        if (request.command == Command::update) {
          if (!domain::Definition::Load(As<Object>(request.body.at("definition")), &mutation.definition) ||
              mutation.definition.kind() != domain::Kind::schedule)
            throw std::invalid_argument("definition");
          for (const auto& id : As<Array>(request.body.at("action_ids"))) {
            const auto& text = As<std::string>(id);
            if (!text.empty() && !contracts::IsStableId(text))
              throw std::invalid_argument("action id");
            mutation.action_ids.push_back(text);
          }
        }
      }
      const auto result = coordinator_.ExecuteMutation(caller, mutation);
      response.status = result.status;
      response.body = result.body;
    } else
      response = Read(caller, request);
  } catch (Status status) {
    response.status = status;
    response.body.clear();
  } catch (const std::invalid_argument&) {
    response.status = Status::invalid;
    response.body.clear();
  } catch (const std::exception&) {
    response.status = Status::unavailable;
    response.body.clear();
  }
  Value checked;
  if (!contracts::ParseJson(contracts::Serialize(response), &checked)) {
    response.status = Status::item_too_large;
    response.body.clear();
  }
  return response;
}

Response IpcDispatcher::Read(const contracts::CallerIdentity& caller, const Request& request) {
  const auto command = request.command;
  const auto& body = request.body;
  Response response{request.request_id, Status::ok, {}};
  if (command == Command::get || command == Command::get_job) {
    Fields(body, {"id"});
    const auto id = Id(body, "id");
    if (command == Command::get) {
      for (const auto& schedule : coordinator_.Schedules(caller))
        if (schedule.identity().schedule_id == id) {
          response.body = schedule.Save();
          return response;
        }
    } else {
      for (const auto& job : coordinator_.Jobs(caller))
        if (job.job_id == id) {
          response.body = JobValue(job).get<Object>();
          if (job_progress_)
            response.body["live"] = Value(job_progress_(job.job_id));
          return response;
        }
    }
    throw Status::not_found;
  }
  if (command == Command::subscribe) {
    Fields(body, {}, {"cursor", "limit", "owner_sid"});
    return Subscribe(caller, request, Owner(body, caller));
  }
  Fields(body, {}, {"cursor", "offset", "limit", "owner_sid", "id", "release"});
  const auto owner = Owner(body, caller), id = Id(body, "id", true), cursor = Id(body, "cursor", true);
  const auto offset = static_cast<size_t>(Number(body, "offset", 0, 0, INT64_MAX));
  const bool exporting = command == Command::export_configuration;
  const auto limit = static_cast<size_t>(Number(body, "limit", exporting ? 65536 : 16, 1, exporting ? 65536 : 64));
  const auto filter = owner + "|" + id;
  if (body.count("release")) {
    if (!As<bool>(body.at("release")) || cursor.empty() || body.count("offset") || body.count("limit"))
      throw std::invalid_argument("release snapshot");
    const auto found = snapshots_.find(cursor);
    if (found == snapshots_.end() || !SameCaller(found->second.caller, caller) || found->second.command != command ||
        found->second.filter != filter)
      throw Status::cursor_expired;
    snapshots_.erase(found);
    response.body = {{"released", Value(true)}};
    return response;
  }
  std::string token = cursor;
  if (cursor.empty()) {
    if (offset)
      throw std::invalid_argument("initial offset");
    Snapshot snapshot;
    snapshot.caller = caller;
    snapshot.command = command;
    snapshot.filter = filter;
    snapshot.expires = milliseconds_() + 30000;
    const auto remember_owner = [&](const std::string& sid) {
      if (owner_status_ && !snapshot.owners.count(sid))
        snapshot.owners.emplace(sid, Value(owner_status_(sid)));
    };
    if (!Subject(coordinator_, caller, id, owner))
      throw Status::not_found;
    if (command == Command::list || exporting) {
      for (const auto& schedule : coordinator_.Schedules(caller))
        if ((owner.empty() || owner == schedule.identity().owner_sid) && (id.empty() || id == schedule.identity().schedule_id)) {
          snapshot.rows.emplace_back(schedule.Save());
          remember_owner(schedule.identity().owner_sid);
        }
    } else if (command == Command::jobs) {
      for (const auto& job : coordinator_.Jobs(caller))
        if ((owner.empty() || owner == job.snapshot.identity().owner_sid) &&
            (id.empty() || id == job.snapshot.identity().schedule_id || id == job.job_id)) {
          snapshot.rows.push_back(JobValue(job));
          if (job_progress_)
            snapshot.rows.back().get<Object>()["live"] = Value(job_progress_(job.job_id));
          remember_owner(job.snapshot.identity().owner_sid);
        }
    } else if (command == Command::logs) {
      for (const auto& record : coordinator_.Journal(caller).changes)
        if ((owner.empty() || owner == record.owner_sid) && (id.empty() || id == record.subject_id)) {
          snapshot.rows.push_back(ChangeValue(record));
          remember_owner(record.owner_sid);
        }
    } else
      throw Status::unknown_command;
    if (exporting) {
      snapshot.text = Value(snapshot.rows).serialize();
      snapshot.rows.clear();
      snapshot.bytes = snapshot.text.size();
    } else
      for (const auto& row : snapshot.rows)
        snapshot.bytes += row.serialize().size();
    snapshot.bytes += Value(snapshot.owners).serialize().size();
    size_t bytes = snapshot.bytes, own = 0;
    for (const auto& pair : snapshots_) {
      bytes += pair.second.bytes;
      if (pair.second.caller.sid == caller.sid)
        ++own;
    }
    if (snapshots_.size() >= 8 || own >= 4 || bytes > 32 * 1024 * 1024)
      throw Status::busy;
    token = NewId();
    snapshots_.emplace(token, std::move(snapshot));
  }
  const auto found = snapshots_.find(token);
  if (found == snapshots_.end() || !SameCaller(found->second.caller, caller) || found->second.command != command ||
      found->second.filter != filter)
    throw Status::cursor_expired;
  const auto& snapshot = found->second;
  if (exporting) {
    if (offset > snapshot.text.size() ||
        (offset < snapshot.text.size() && (static_cast<unsigned char>(snapshot.text[offset]) & 0xc0) == 0x80))
      throw std::invalid_argument("export offset");
    size_t end = std::min(snapshot.text.size(), offset + limit);
    while (end > offset && end < snapshot.text.size() && (static_cast<unsigned char>(snapshot.text[end]) & 0xc0) == 0x80)
      --end;
    if (end == offset && offset < snapshot.text.size())
      throw std::invalid_argument("export character");
    response.body = {{"cursor", Value(token)},
                     {"chunk", Value(snapshot.text.substr(offset, end - offset))},
                     {"next_offset", Value(static_cast<int64_t>(end))},
                     {"total_bytes", Value(static_cast<int64_t>(snapshot.text.size()))},
                     {"done", Value(end == snapshot.text.size())}};
  } else {
    if (offset > snapshot.rows.size())
      throw std::invalid_argument("page offset");
    Array rows;
    size_t index = offset, bytes = 0;
    while (index < snapshot.rows.size() && rows.size() < limit) {
      const auto size = snapshot.rows[index].serialize().size();
      if (size > 768 * 1024) {
        if (rows.empty())
          throw Status::item_too_large;
        break;
      }
      if (bytes + size > 768 * 1024)
        break;
      bytes += size;
      rows.push_back(snapshot.rows[index++]);
    }
    response.body = {{"cursor", Value(token)},
                     {"items", Value(rows)},
                     {"next_offset", Value(static_cast<int64_t>(index))},
                     {"count", Value(static_cast<int64_t>(snapshot.rows.size()))},
                     {"done", Value(index == snapshot.rows.size())}};
    if (owner_status_)
      response.body["owner_status"] = Value(snapshot.owners);
  }
  return response;
}

Response IpcDispatcher::Subscribe(const contracts::CallerIdentity& caller, const Request& request, const std::string& owner) {
  const auto token = Id(request.body, "cursor", true);
  const auto limit = static_cast<size_t>(Number(request.body, "limit", 16, 1, 64));
  auto view = coordinator_.Journal(caller);
  if (!owner.empty()) {
    for (auto i = view.owners.begin(); i != view.owners.end();)
      if (i->first != owner)
        i = view.owners.erase(i);
      else
        ++i;
    view.changes.erase(std::remove_if(view.changes.begin(),
                                      view.changes.end(),
                                      [&](const auto& record) {
                                        return record.owner_sid != owner;
                                      }),
                       view.changes.end());
  }
  Subscription next;
  next.caller = caller;
  next.filter = owner;
  next.expires = milliseconds_() + 30000;
  Array rows;
  if (token.empty())
    next.positions = view.owners;
  else {
    const auto found = subscriptions_.find(token);
    if (found == subscriptions_.end() || !SameCaller(found->second.caller, caller) || found->second.filter != owner)
      throw Status::cursor_expired;
    next.positions = found->second.positions;
    for (const auto& pair : next.positions) {
      const auto current = view.owners.find(pair.first);
      if (current == view.owners.end() || current->second.epoch != pair.second.epoch || current->second.sequence < pair.second.sequence)
        throw Status::cursor_expired;
    }
    for (const auto& pair : view.owners) {
      auto position = next.positions.find(pair.first);
      const uint64_t sequence = position == next.positions.end() ? 0 : position->second.sequence;
      uint64_t first = pair.second.sequence + 1;
      for (const auto& record : view.changes)
        if (record.owner_sid == pair.first)
          first = std::min(first, record.sequence);
      if (pair.second.sequence > sequence && first > sequence + 1)
        throw Status::cursor_expired;
      if (position == next.positions.end())
        next.positions.emplace(pair.first, JournalOwner{pair.second.epoch, 0});
    }
    for (const auto& record : view.changes) {
      auto& position = next.positions.at(record.owner_sid);
      if (record.sequence > position.sequence && rows.size() < limit) {
        rows.push_back(ChangeValue(record));
        position.sequence = record.sequence;
      }
    }
    if (rows.empty())
      return {request.request_id, Status::ok, {{"cursor", Value(token)}, {"items", Value(rows)}, {"count", Value(int64_t{0})}}};
  }
  if (subscriptions_.size() >= 64)
    subscriptions_.erase(subscriptions_.begin());
  const auto new_token = NewId();
  subscriptions_.emplace(new_token, std::move(next));
  return {request.request_id,
          Status::ok,
          {{"cursor", Value(new_token)}, {"items", Value(rows)}, {"count", Value(static_cast<int64_t>(rows.size()))}}};
}
}  // namespace service
}  // namespace backup
