#include "stdafx.h"

#include "service_client.h"

#include <set>
#include <stdexcept>

#include "../contracts/build_identity.h"

namespace backup {
namespace client {
namespace {
using Value = picojson::value;
using Object = picojson::object;
using Array = picojson::array;
using Command = contracts::Command;
using Status = contracts::Status;

template <class T>
const T& As(const Value& value) {
  if (!value.is<T>())
    throw std::invalid_argument("client response type");
  return value.get<T>();
}

std::string Text(const Object& object, const char* key) {
  return As<std::string>(object.at(key));
}

int64_t Number(const Object& object, const char* key, int64_t high = INT64_MAX) {
  const auto value = As<int64_t>(object.at(key));
  if (value < 0 || value > high)
    throw std::invalid_argument("client number");
  return value;
}

void Owner(const Snapshot& view, const std::string& owner) {
  if (!contracts::IsOwnerSid(owner) || (!view.caller.elevated_administrator && owner != view.caller.sid) ||
      (!view.owner_filter.empty() && owner != view.owner_filter))
    throw std::invalid_argument("client owner");
}

bool Same(const contracts::CallerIdentity& a, const contracts::CallerIdentity& b) {
  return a.sid == b.sid && a.elevated_administrator == b.elevated_administrator;
}

void CheckJob(const Snapshot& view, const Value& value) {
  const auto& row = As<Object>(value);
  if (!contracts::IsStableId(Text(row, "id")))
    throw std::invalid_argument("job id");
  domain::OwnedSchedule schedule;
  if (!domain::OwnedSchedule::Load(As<Object>(row.at("schedule")), &schedule))
    throw std::invalid_argument("job snapshot");
  Owner(view, schedule.identity().owner_sid);
  Number(row, "status", 4);
  Number(row, "error", MAXDWORD);
  As<bool>(row.at("cancel_requested"));
  As<bool>(row.at("reporting_failed"));
  const auto& actions = As<Array>(row.at("actions"));
  if (actions.size() > schedule.action_ids().size())
    throw std::invalid_argument("job results");
  for (size_t i = 0; i < actions.size(); ++i) {
    const auto& action = As<Object>(actions[i]);
    if (Text(action, "action_id") != schedule.action_ids()[i])
      throw std::invalid_argument("result id");
    As<bool>(action.at("success"));
    Number(action, "error", MAXDWORD);
    Text(action, "stage");
    Text(action, "path");
  }
}
}  // namespace

Model::Model(Exchange exchange) : exchange_(std::move(exchange)) {
}

void Model::Offline() {
  snapshot_ = {};
}

bool Model::Call(const contracts::Request& request, contracts::Response* response, const std::atomic_bool& cancelled) {
  error_ = 0;
  Value checked;
  if (cancelled.load() || !contracts::ParseJson(contracts::Serialize(request), &checked)) {
    status_ = Status::invalid;
    error_ = cancelled.load() ? ERROR_CANCELLED : ERROR_INVALID_DATA;
    return false;
  }
  bool exchanged = false;
  try {
    exchanged = exchange_(request, response, cancelled, &error_);
  } catch (...) {
    error_ = ERROR_UNHANDLED_EXCEPTION;
  }
  if (!exchanged) {
    status_ = Status::unavailable;
    Offline();
    return false;
  }
  if (response->request_id != request.request_id || !contracts::ParseJson(contracts::Serialize(*response), &checked)) {
    status_ = Status::invalid;
    error_ = ERROR_INVALID_DATA;
    Offline();
    return false;
  }
  status_ = response->status;
  return status_ == Status::ok;
}

bool Model::Hello(const std::atomic_bool& cancelled, Snapshot* next) {
  contracts::Response response;
  if (!Call({service::NewId(), Command::hello, {}}, &response, cancelled))
    return false;
  next->caller = {Text(response.body, "owner_sid"), As<bool>(response.body.at("administrator"))};
  next->epoch = Text(response.body, "epoch");
  if (!contracts::IsOwnerSid(next->caller.sid) || !contracts::IsStableId(next->epoch) ||
      Number(response.body, "maximum_frame") != contracts::kMaximumFrame || Text(response.body, "build") != contracts::BuildIdentity())
    throw std::invalid_argument("hello");
  if (!Same(identity_, next->caller)) {
    identity_ = next->caller;
    ++generation_;
    pending_.reset();
    Offline();
  }
  return true;
}

bool Model::Page(Command command, Snapshot* next, Array* rows, const std::atomic_bool& cancelled) {
  std::string cursor;
  int64_t offset = 0, total = -1;
  size_t bytes = 0;
  for (size_t page = 0; page < 4097; ++page) {
    Object body{{"limit", Value(int64_t{64})}};
    if (!next->owner_filter.empty())
      body["owner_sid"] = Value(next->owner_filter);
    if (!cursor.empty()) {
      body["cursor"] = Value(cursor);
      body["offset"] = Value(offset);
    }
    contracts::Response response;
    if (!Call({service::NewId(), command, body}, &response, cancelled))
      return false;
    const auto token = Text(response.body, "cursor");
    const auto count = Number(response.body, "count", command == Command::jobs ? 4096 : 1024);
    const auto end = Number(response.body, "next_offset", count);
    const auto& items = As<Array>(response.body.at("items"));
    const bool done = As<bool>(response.body.at("done"));
    if (!contracts::IsStableId(token) || (!cursor.empty() && token != cursor) || (total >= 0 && count != total) || end < offset ||
        static_cast<uint64_t>(end - offset) != items.size() || done != (end == count) || (!done && items.empty()))
      throw std::invalid_argument("snapshot page");
    total = count;
    cursor = token;
    offset = end;
    bytes += Value(items).serialize().size();
    if (bytes > 32 * 1024 * 1024)
      throw std::invalid_argument("snapshot budget");
    rows->insert(rows->end(), items.begin(), items.end());
    const auto owners = response.body.find("owner_status");
    if (owners != response.body.end())
      for (const auto& pair : As<Object>(owners->second)) {
        Owner(*next, pair.first);
        const auto& facts = As<Object>(pair.second);
        As<bool>(facts.at("ready"));
        As<bool>(facts.at("checked"));
        Number(facts, "error", MAXDWORD);
        if (facts.count("display_name") && Text(facts, "display_name").size() > 512)
          throw std::invalid_argument("owner display name");
        next->owners[pair.first] = pair.second;
      }
    if (done) {
      body.erase("offset");
      body.erase("limit");
      body["cursor"] = Value(cursor);
      body["release"] = Value(true);
      return Call({service::NewId(), command, std::move(body)}, &response, cancelled);
    }
  }
  throw std::invalid_argument("snapshot pages");
}

bool Model::Refresh(const std::string& owner, const std::atomic_bool& cancelled) {
  try {
    Snapshot next;
    if (!Hello(cancelled, &next)) {
      Offline();
      return false;
    }
    if (!owner.empty() && (!contracts::IsOwnerSid(owner) || (!next.caller.elevated_administrator && owner != next.caller.sid)))
      throw std::invalid_argument("owner filter");
    next.owner_filter = owner;
    Array schedules;
    if (!Page(Command::list, &next, &schedules, cancelled) || !Page(Command::jobs, &next, &next.jobs, cancelled) ||
        !Page(Command::logs, &next, &next.logs, cancelled)) {
      Offline();
      return false;
    }
    std::set<std::string> ids;
    for (const auto& value : schedules) {
      domain::OwnedSchedule schedule;
      if (!domain::OwnedSchedule::Load(As<Object>(value), &schedule) || !ids.insert(schedule.identity().schedule_id).second)
        throw std::invalid_argument("schedule snapshot");
      Owner(next, schedule.identity().owner_sid);
      next.schedules.push_back(std::move(schedule));
    }
    ids.clear();
    for (const auto& job : next.jobs) {
      CheckJob(next, job);
      if (!ids.insert(Text(As<Object>(job), "id")).second)
        throw std::invalid_argument("duplicate job");
    }
    ids.clear();
    for (const auto& value : next.logs) {
      const auto& row = As<Object>(value);
      Owner(next, Text(row, "owner_sid"));
      if (!contracts::IsStableId(Text(row, "id")) || !ids.insert(Text(row, "id")).second)
        throw std::invalid_argument("log id");
      Text(row, "kind");
      Text(row, "subject_id");
      Number(row, "error", MAXDWORD);
    }
    next.connected = true;
    snapshot_ = std::move(next);
    status_ = Status::ok;
    return true;
  } catch (...) {
    status_ = Status::invalid;
    error_ = ERROR_INVALID_DATA;
    Offline();
    return false;
  }
}

bool Model::Mutate(Command command, Object body, const std::atomic_bool& cancelled) {
  if (!snapshot_.connected || pending_ || !contracts::IsMutation(command) || body.count("epoch")) {
    status_ = Status::unavailable;
    return false;
  }
  body["epoch"] = Value(snapshot_.epoch);
  contracts::Request candidate{service::NewId(), command, std::move(body)};
  Value checked;
  if (!contracts::ParseJson(contracts::Serialize(candidate), &checked)) {
    status_ = Status::invalid;
    error_ = ERROR_INVALID_DATA;
    return false;
  }
  pending_identity_ = identity_;
  pending_ = std::move(candidate);
  return SendPending(cancelled);
}

bool Model::SendPending(const std::atomic_bool& cancelled) {
  contracts::Response response;
  if (!pending_ || !Same(identity_, pending_identity_)) {
    status_ = Status::request_expired;
    return false;
  }
  if (!Call(*pending_, &response, cancelled)) {
    // A transport failure or unavailable service leaves outcome uncertain.
    if (error_ || status_ == Status::unavailable)
      return false;
    pending_.reset();
    return false;
  }
  try {
    const auto id = Text(response.body, "id"), owner = Text(response.body, "owner_sid");
    const auto expected_owner = pending_->command == Command::create_for_owner
                                    ? Text(pending_->body, "owner_sid")
                                    : (pending_->command == Command::create ? identity_.sid : owner);
    if (!contracts::IsStableId(id) || !contracts::IsOwnerSid(owner) || owner != expected_owner ||
        (!identity_.elevated_administrator && owner != identity_.sid) || (pending_->body.count("id") && id != Text(pending_->body, "id")))
      throw std::invalid_argument("mutation reply");
    if (pending_->command == Command::create || pending_->command == Command::create_for_owner || pending_->command == Command::update) {
      const auto revision = Number(response.body, "revision");
      const auto previous = pending_->command == Command::update ? Number(pending_->body, "expected_revision") : 0;
      if (previous == INT64_MAX || revision != previous + 1)
        throw std::invalid_argument("mutation revision");
    }
  } catch (...) {
    status_ = Status::invalid;
    error_ = ERROR_INVALID_DATA;
    Offline();
    return false;
  }
  pending_.reset();
  return true;
}

bool Model::Retry(const std::atomic_bool& cancelled) {
  try {
    Snapshot next;
    if (!Hello(cancelled, &next))
      return false;
    return SendPending(cancelled);
  } catch (...) {
    status_ = Status::invalid;
    error_ = ERROR_INVALID_DATA;
    Offline();
    return false;
  }
}

Session::Session(Exchange exchange) : model_(std::move(exchange)), thread_(&Session::Run, this) {
}

Session::~Session() {
  Stop();
}

void Session::Stop() {
  cancelled_.store(true);
  wake_.notify_all();
  if (thread_.joinable())
    thread_.join();
  std::lock_guard<std::mutex> lock(mutex_);
  view_.snapshot = {};
  view_.busy = false;
  operation_.reset();
}

View Session::Read() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return view_;
}

View Session::State() const {
  std::lock_guard<std::mutex> lock(mutex_);
  View state;
  state.busy = view_.busy;
  state.pending = view_.pending;
  state.serial = view_.serial;
  state.identity_generation = view_.identity_generation;
  state.completion = view_.completion;
  state.status = view_.status;
  state.error = view_.error;
  state.snapshot.connected = view_.snapshot.connected;
  state.snapshot.owner_filter = view_.snapshot.owner_filter;
  return state;
}

bool Session::Queue(Operation operation) {
  std::lock_guard<std::mutex> lock(mutex_);
  if (cancelled_.load() || view_.busy)
    return false;
  if (operation.work == Work::mutation && (!view_.snapshot.connected || view_.pending))
    return false;
  if (operation.work == Work::retry && !view_.pending)
    return false;
  view_.busy = true;
  operation_ = std::move(operation);
  wake_.notify_one();
  return true;
}

bool Session::Refresh(std::string owner) {
  return Queue({Work::refresh, Command::hello, {}, std::move(owner)});
}

bool Session::Submit(Command command, Object body) {
  return Queue({Work::mutation, command, std::move(body), {}});
}

bool Session::Retry() {
  return Queue({Work::retry, Command::hello, {}, {}});
}

void Session::Run() {
  for (;;) {
    Operation operation;
    {
      std::unique_lock<std::mutex> lock(mutex_);
      wake_.wait(lock, [&] {
        return cancelled_.load() || operation_.has_value();
      });
      if (cancelled_.load())
        return;
      operation = std::move(*operation_);
      operation_.reset();
    }
    try {
      if (operation.work == Work::refresh)
        model_.Refresh(operation.owner, cancelled_);
      else if (operation.work == Work::retry)
        model_.Retry(cancelled_);
      else
        model_.Mutate(operation.command, std::move(operation.body), cancelled_);
    } catch (...) { /* Publish an unavailable view below, never execute locally. */
    }
    std::lock_guard<std::mutex> lock(mutex_);
    view_.snapshot = model_.snapshot();
    view_.pending = model_.pending();
    view_.busy = false;
    view_.status = model_.status();
    view_.error = model_.error();
    view_.identity_generation = model_.identity_generation();
    ++view_.serial;
    if (operation.work != Work::refresh)
      ++view_.completion;
  }
}

Exchange NativeExchange() {
  auto pipe = std::make_shared<service::PipeClient>(service::ServerTrust{L"BackUpTime", nullptr, false});
  return [pipe](const contracts::Request& request, contracts::Response* response, const std::atomic_bool& cancelled, DWORD* error) {
    return pipe->Call(L"\\\\.\\pipe\\BackUpTime", request, response, 1000, &cancelled, error);
  };
}
}  // namespace client
}  // namespace backup
