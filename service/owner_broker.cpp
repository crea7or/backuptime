#include "stdafx.h"

#include "owner_broker.h"

#include <bcrypt.h>

#include <algorithm>
#include <chrono>
#include <stdexcept>
#include <thread>

namespace backup {
namespace service {
namespace {
using Object = picojson::object;
using Value = picojson::value;
using Status = contracts::Status;
using Command = contracts::Command;

template <typename T>
const T& As(const Value& value) {
  if (!value.is<T>())
    throw std::invalid_argument("type");
  return value.get<T>();
}

void Keys(const Object& value, std::initializer_list<const char*> names) {
  if (value.size() != names.size())
    throw std::invalid_argument("fields");
  for (auto name : names)
    if (!value.count(name))
      throw std::invalid_argument("field");
}

std::string Text(const Object& value, const char* name) {
  return As<std::string>(value.at(name));
}

size_t Index(const Object& value) {
  const auto number = As<int64_t>(value.at("index"));
  if (number < 0)
    throw std::invalid_argument("index");
  return static_cast<size_t>(number);
}

bool SystemOwner(const std::string& sid) {
  return sid == "S-1-5-18" || sid == "S-1-5-19" || sid == "S-1-5-20";
}
}  // namespace

std::string NewCapability() {
  unsigned char bytes[32] = {};
  if (BCryptGenRandom(nullptr, bytes, sizeof(bytes), BCRYPT_USE_SYSTEM_PREFERRED_RNG) < 0)
    throw std::runtime_error("capability entropy");
  const char hex[] = "0123456789abcdef";
  std::string value;
  for (const auto byte : bytes) {
    value += hex[byte >> 4];
    value += hex[byte & 15];
  }
  return value;
}

bool IsCapability(const std::string& value) {
  return value.size() == 64 && std::all_of(value.begin(), value.end(), [](char c) {
           return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f');
         });
}

bool ValidTask(const TaskFacts& facts, const std::string& owner, const std::wstring& worker) {
  return contracts::IsOwnerSid(owner) && !SystemOwner(owner) && facts.owner_sid == owner && facts.enabled && facts.demand &&
         facts.least_privilege && facts.parallel && facts.conditions_clear && facts.unlimited && facts.protected_task &&
         facts.actions == 1 && !facts.triggers && !worker.empty() && _wcsicmp(facts.executable.c_str(), worker.c_str()) == 0 &&
         facts.arguments == L"--ticket $(Arg0)" &&
         _wcsicmp(facts.directory.c_str(), worker.substr(0, worker.find_last_of(L'\\')).c_str()) == 0;
}

bool EligibleTask(const TaskFacts& facts, const JobRecord* job) {
  if (facts.logon == contracts::LogonMode::interactive)
    return facts.signed_in;
  if (facts.logon == contracts::LogonMode::password)
    return true;
  if (facts.logon != contracts::LogonMode::s4u)
    return false;
  // File providers/EFS/custom paths cannot be safely preflighted as the broker.
  // Until qualified owner-side capability detection exists, deny all S4U file jobs.
  if (!job)
    return false;
  for (const auto& action : job->snapshot.definition().children("actions"))
    if (action.kind() == domain::Kind::copy || action.kind() == domain::Kind::sync || action.kind() == domain::Kind::archive ||
        action.kind() == domain::Kind::remove || action.kind() == domain::Kind::execute)
      return false;
  return true;
}

std::string ActionDigest(const domain::Definition& action) {
  return RequestDigest({"00000000-0000-0000-0000-000000000001", Command::run, {{"definition", Value(action.Save())}}});
}

bool AllowsPower(const std::vector<PowerGrant>& grants, const JobRecord& job, size_t index) {
  const auto& actions = job.snapshot.definition().children("actions");
  if (index >= actions.size() || actions[index].kind() != domain::Kind::power)
    return false;
  const auto& identity = job.snapshot.identity();
  return std::any_of(grants.begin(), grants.end(), [&](const PowerGrant& grant) {
    return grant.owner_sid == identity.owner_sid && grant.schedule_id == identity.schedule_id && grant.revision == identity.revision &&
           grant.action_id == job.snapshot.action_ids()[index] && grant.digest == ActionDigest(actions[index]);
  });
}

struct OwnerBroker::Control {
  struct ExternalState {
    size_t index = 0;
    std::string id;
    DWORD process = 0;
    uint64_t deadline = 0;
    bool delivered = false, done = false, success = false;
    DWORD error = 0;
  };

  JobRecord job;
  std::wstring lease;
  std::string ticket;
  std::unique_ptr<TaskRun> task;
  PipePeer peer;
  bool started = false, cancelled = false, reported = false, finished = false;
  uint64_t launched = 0;
  engine::JobResult result;
  Object progress;
  std::map<size_t, ExternalState> external;
};

struct OwnerBroker::Session {
  PipePeer peer;
  uint64_t seen = 0;
};

Object OwnerBroker::Progress(const std::string& job) const {
  for (const auto& ticket : tickets_)
    if (auto control = ticket.second.lock())
      if (control->job.job_id == job && !control->finished)
        return control->progress;
  return {};
}

class OwnerBroker::OwnerWorker : public Worker {
 public:

  OwnerWorker(OwnerBroker& broker, std::shared_ptr<Control> control) : broker_(broker), control_(std::move(control)) {
  }

  ~OwnerWorker() override {
    if (control_->started && !control_->finished) {
      try {
        broker_.Cancel(*control_);
        broker_.Join(*control_);
      } catch (...) {}
    }
  }

  bool Start() override {
    if (control_->started)
      return false;
    control_->started = true;
    control_->launched = broker_.milliseconds_();
    try {
      control_->task = broker_.platform_.Launch(control_->job.snapshot.identity().owner_sid, control_->ticket);
    } catch (...) {
      control_->task.reset();
    }
    if (!control_->task) {
      control_->finished = true;
      control_->result.error = GetLastError() ? GetLastError() : ERROR_LOGON_FAILURE;
      return true;
    }
    return true;
  }

  bool Finished() const override {
    broker_.Check(*control_);
    return control_->finished;
  }

  void Cancel() override {
    broker_.Cancel(*control_);
  }

  engine::JobResult Join() override {
    return broker_.Join(*control_);
  }

 private:

  OwnerBroker& broker_;
  std::shared_ptr<Control> control_;
};

OwnerBroker::OwnerBroker(OwnerPlatform& platform,
                         std::wstring worker,
                         std::vector<PowerGrant> grants,
                         std::function<uint64_t()> milliseconds)
    : platform_(platform), worker_(std::move(worker)), grants_(std::move(grants)), milliseconds_(std::move(milliseconds)) {
}

OwnerBroker::~OwnerBroker() = default;

picojson::object OwnerBroker::OwnerStatus(const std::string& owner) const {
  const auto found = statuses_.find(owner);
  return found == statuses_.end() ? Object{{"ready", Value(false)}, {"error", Value(int64_t{ERROR_IO_PENDING})}, {"checked", Value(false)}}
                                  : found->second;
}

bool OwnerBroker::Ready(const std::string& owner) {
  TaskFacts facts;
  bool ready = false;
  bool validated = false;
  DWORD error = ERROR_SUCCESS;
  SetLastError(ERROR_SUCCESS);
  try {
    if (!platform_.Inspect(owner, &facts))
      error = GetLastError() ? GetLastError() : ERROR_NOT_FOUND;
    else if (!ValidTask(facts, owner, worker_))
      error = ERROR_ACCESS_DENIED;
    else {
      validated = true;
      if (!EligibleTask(facts, nullptr))
        error = facts.logon == contracts::LogonMode::interactive ? ERROR_NO_SUCH_LOGON_SESSION : ERROR_NOT_SUPPORTED;
      else
        ready = true;
    }
  } catch (...) {
    error = GetLastError() ? GetLastError() : ERROR_GEN_FAILURE;
  }
  if (!statuses_.count(owner) && statuses_.size() >= 1024)
    statuses_.erase(statuses_.begin());
  statuses_[owner] = {{"ready", Value(ready)}, {"error", Value(static_cast<int64_t>(error))}, {"checked", Value(true)}};
  if (validated && !facts.display_name.empty() && facts.display_name.size() <= 512)
    statuses_[owner]["display_name"] = Value(facts.display_name);
  SetLastError(error);
  return ready;
}

std::unique_ptr<Worker> OwnerBroker::Prepare(const JobRecord& job, const std::wstring& lease) {
  TaskFacts facts;
  if (lease.empty() || !platform_.Inspect(job.snapshot.identity().owner_sid, &facts) ||
      !ValidTask(facts, job.snapshot.identity().owner_sid, worker_) || !EligibleTask(facts, &job))
    return {};
  Value encoded = EncodeJob(job);
  if (!contracts::ParseJson(encoded.serialize(), &encoded) || encoded.serialize().size() > 700 * 1024)
    return {};
  auto control = std::make_shared<Control>();
  control->job = job;
  control->lease = lease;
  control->ticket = NewCapability();
  tickets_[control->ticket] = control;
  return std::make_unique<OwnerWorker>(*this, std::move(control));
}

std::unique_ptr<Worker> OwnerBroker::Recover(const JobRecord& job, const std::wstring&) {
  TaskFacts facts;
  if (!platform_.Inspect(job.snapshot.identity().owner_sid, &facts) || !ValidTask(facts, job.snapshot.identity().owner_sid, worker_) ||
      !platform_.Quiesce(job.snapshot.identity().owner_sid))
    throw std::runtime_error("owner worker termination unverified");
  return {};
}

void OwnerBroker::Cancel(Control& control) {
  control.cancelled = true;
  for (auto& pair : control.external)
    if (!pair.second.done) {
      pair.second.done = true;
      pair.second.error = ERROR_CANCELLED;
    }
}

void OwnerBroker::Check(Control& control) {
  if (!control.started || control.finished)
    return;
  if (!control.peer.process && milliseconds_() - control.launched > 30000) {
    Cancel(control);
    control.task->Stop();
  }
  if (!control.task->Finished())
    return;
  if (control.peer.process && WaitForSingleObject(control.peer.process.get(), 0) != WAIT_OBJECT_0)
    return;
  control.finished = true;
  if (!control.reported) {
    control.result = {};
    control.result.cancelled = control.cancelled;
    control.result.error = control.cancelled ? ERROR_CANCELLED : ERROR_PROCESS_ABORTED;
  }
}

engine::JobResult OwnerBroker::Join(Control& control) {
  if (!control.started)
    return {};
  Cancel(control);
  const uint64_t start = GetTickCount64();
  bool stopped = false;
  for (;;) {
    if (drain_)
      drain_();
    Check(control);
    if (control.finished)
      return control.result;
    const auto elapsed = GetTickCount64() - start;
    if (elapsed > 5000 && !stopped) {
      control.task->Stop();
      stopped = true;
    }
    if (elapsed > 15000)
      throw std::runtime_error("owner worker did not terminate");
    std::this_thread::sleep_for(std::chrono::milliseconds(10));
  }
}

void OwnerBroker::Expire() {
  for (auto i = tickets_.begin(); i != tickets_.end();)
    if (i->second.expired())
      i = tickets_.erase(i);
    else
      ++i;
  for (auto i = sessions_.begin(); i != sessions_.end();) {
    if (milliseconds_() - i->second->seen > 3000 || WaitForSingleObject(i->second->peer.process.get(), 0) != WAIT_TIMEOUT)
      i = sessions_.erase(i);
    else
      ++i;
  }
  for (const auto& pair : tickets_)
    if (const auto control = pair.second.lock()) {
      for (auto& action : control->external) {
        auto& state = action.second;
        if (!state.done && (milliseconds_() >= state.deadline || !sessions_.count(state.process))) {
          state.done = true;
          state.error = milliseconds_() >= state.deadline ? ERROR_TIMEOUT : ERROR_NO_SUCH_LOGON_SESSION;
        }
      }
    }
}

contracts::Response OwnerBroker::Handle(const PipePeer& peer, const std::string& bytes) {
  contracts::Request request;
  contracts::Response response;
  try {
    Expire();
    response.status = contracts::ParseRequest(bytes, &request);
    response.request_id = request.request_id;
    if (response.status != Status::ok)
      return response;
    if (!peer.process || peer.caller.elevated_administrator || !contracts::IsOwnerSid(peer.caller.sid))
      throw Status::not_found;
    const auto role = Text(request.body, "role");
    if (role == "worker")
      response = WorkerRequest(peer, request);
    else if (role == "session")
      response = SessionRequest(peer, request);
    else
      throw Status::not_found;
  } catch (Status status) {
    response.status = status;
    response.body.clear();
  } catch (const std::exception&) {
    response.status = Status::invalid;
    response.body.clear();
  }
  Value checked;
  if (!contracts::ParseJson(contracts::Serialize(response), &checked)) {
    response.status = Status::item_too_large;
    response.body.clear();
  }
  return response;
}

contracts::Response OwnerBroker::WorkerRequest(const PipePeer& peer, const contracts::Request& request) {
  const auto ticket = Text(request.body, "ticket");
  if (!IsCapability(ticket))
    throw Status::not_found;
  const auto found = tickets_.find(ticket);
  const auto control = found == tickets_.end() ? nullptr : found->second.lock();
  if (!control || !control->started || control->finished || control->job.snapshot.identity().owner_sid != peer.caller.sid ||
      !platform_.Verify(peer, PeerRole::worker, peer.caller.sid))
    throw Status::not_found;
  if (control->peer.process && control->peer.process_id != peer.process_id)
    throw Status::not_found;
  if (!control->peer.process) {
    for (const auto& entry : tickets_)
      if (const auto other = entry.second.lock())
        if (other.get() != control.get() && !other->finished && other->peer.process_id == peer.process_id)
          throw Status::not_found;
    control->peer = peer;
  }
  auto& job = control->job;
  contracts::Response response{request.request_id, Status::ok, {}};
  switch (request.command) {
    case Command::get_job:
      if (control->cancelled || control->reported)
        throw Status::not_found;
      Keys(request.body, {"role", "ticket"});
      response.body = {{"job", EncodeJob(job)}, {"lease", Value(Utf8(control->lease))}, {"job_schema", Value(int64_t{3})}};
      break;
    case Command::subscribe:
      if (request.body.count("progress")) {
        Keys(request.body, {"role", "ticket", "progress"});
        const auto& progress = As<Object>(request.body.at("progress"));
        if (control->reported)
          throw Status::conflict;
        if (!progress.empty()) {
          Keys(progress, {"index", "code", "error", "source", "target", "stage"});
          const auto index = As<int64_t>(progress.at("index")), code = As<int64_t>(progress.at("code")),
                     error = As<int64_t>(progress.at("error"));
          if (index < 0 || static_cast<uint64_t>(index) >= job.snapshot.action_ids().size() || code < 0 ||
              code > static_cast<int64_t>(engine::EventCode::worker_failed) || error < 0 || error > MAXDWORD ||
              Text(progress, "source").size() > 16384 || Text(progress, "target").size() > 16384 || Text(progress, "stage").size() > 1024)
            throw Status::invalid;
          control->progress = progress;
        }
      } else
        Keys(request.body, {"role", "ticket"});
      response.body = {{"cancelled", Value(control->cancelled)}};
      break;
    case Command::run:
      if (control->reported)
        throw Status::conflict;
      Keys(request.body, {"role", "ticket", "index", "deadline"});
      if (As<int64_t>(request.body.at("deadline")) < 1)
        throw Status::invalid;
      response.body = External(*control, Index(request.body), static_cast<uint64_t>(As<int64_t>(request.body.at("deadline"))));
      break;
    case Command::update: {
      Keys(request.body, {"role", "ticket", "job"});
      JobRecord completed;
      if (!DecodeJob(request.body.at("job"), &completed) || completed.status == JobStatus::accepted || completed.job_id != job.job_id ||
          Value(completed.snapshot.Save()).serialize() != Value(job.snapshot.Save()).serialize() ||
          completed.trigger.schedule_id != job.trigger.schedule_id || completed.trigger.revision != job.trigger.revision ||
          completed.trigger.event_index != job.trigger.event_index || completed.trigger.minute != job.trigger.minute ||
          completed.trigger.context.device_path != job.trigger.context.device_path)
        throw Status::invalid;
      if (completed.cancel_requested != job.cancel_requested || completed.power_intents != job.power_intents)
        throw Status::invalid;
      if (control->reported) {
        auto expected = job;
        expected.result = control->result;
        expected.status =
            expected.result.success ? JobStatus::succeeded : (expected.result.cancelled ? JobStatus::cancelled : JobStatus::failed);
        if (EncodeJob(expected).serialize() != EncodeJob(completed).serialize())
          throw Status::conflict;
      }
      if (!control->reported) {
        control->result = completed.result;
        control->reported = true;
      }
      break;
    }
    default:
      throw Status::unknown_command;
  }
  return response;
}

picojson::object OwnerBroker::External(Control& control, size_t index, uint64_t deadline) {
  const auto& actions = control.job.snapshot.definition().children("actions");
  if (index >= actions.size())
    throw Status::invalid;
  const auto& action = actions[index];
  if (action.kind() != domain::Kind::message && action.kind() != domain::Kind::sound && action.kind() != domain::Kind::power)
    throw Status::invalid;
  auto found = control.external.find(index);
  if (found == control.external.end()) {
    Control::ExternalState state;
    state.index = index;
    state.id = NewId();
    state.deadline = milliseconds_() + 30000;
    if (control.cancelled) {
      state.done = true;
      state.error = ERROR_CANCELLED;
    } else if (action.kind() == domain::Kind::power) {
      state.done = true;
      // Persist the spend before native power. A failed/ambiguous admission
      // cannot invoke it; the persisted job intent prevents replay after crash.
      if (AllowsPower(grants_, control.job, index) && power_admission_ && milliseconds_() < deadline) {
        SetLastError(ERROR_SUCCESS);
        if (power_admission_(control.job.job_id, index)) {
          if (control.cancelled || milliseconds_() >= deadline) {
            state.error = control.cancelled ? ERROR_CANCELLED : ERROR_TIMEOUT;
          } else if (WaitForSingleObject(control.peer.process.get(), 0) != WAIT_TIMEOUT) {
            state.error = ERROR_PROCESS_ABORTED;
          } else {
            state.success = platform_.Power(action);
            state.error = state.success ? 0 : GetLastError();
          }
        } else
          state.error = GetLastError() ? GetLastError() : ERROR_ACCESS_DENIED;
      } else
        state.error = milliseconds_() >= deadline ? ERROR_TIMEOUT : ERROR_ACCESS_DENIED;
    } else {
      for (const auto& session : sessions_)
        if (session.second->peer.caller.sid == control.job.snapshot.identity().owner_sid &&
            platform_.Verify(session.second->peer, PeerRole::session, session.second->peer.caller.sid)) {
          state.process = session.first;
          break;
        }
      if (!state.process) {
        state.done = true;
        state.error = ERROR_NO_SUCH_LOGON_SESSION;
      }
    }
    found = control.external.emplace(index, std::move(state)).first;
  }
  const auto& state = found->second;
  return {{"done", Value(state.done)}, {"success", Value(state.success)}, {"error", Value(static_cast<int64_t>(state.error))}};
}

contracts::Response OwnerBroker::SessionRequest(const PipePeer& peer, const contracts::Request& request) {
  if (!peer.session_id || !platform_.Verify(peer, PeerRole::session, peer.caller.sid))
    throw Status::not_found;
  contracts::Response response{request.request_id, Status::ok, {}};
  if (request.command == Command::hello) {
    Keys(request.body, {"role"});
    for (const auto& session : sessions_)
      if (session.first != peer.process_id && session.second->peer.caller.sid == peer.caller.sid &&
          session.second->peer.session_id == peer.session_id)
        throw Status::busy;
    if (!sessions_.count(peer.process_id) && sessions_.size() >= 16)
      throw Status::busy;
    auto session = std::make_unique<Session>();
    session->peer = peer;
    session->seen = milliseconds_();
    sessions_[peer.process_id] = std::move(session);
    return response;
  }
  const auto registered = sessions_.find(peer.process_id);
  if (registered == sessions_.end() || registered->second->peer.caller.sid != peer.caller.sid ||
      registered->second->peer.session_id != peer.session_id)
    throw Status::not_found;
  registered->second->seen = milliseconds_();
  if (request.command == Command::subscribe)
    Keys(request.body, {"role"});
  else if (request.command == Command::get)
    Keys(request.body, {"role", "id"});
  else if (request.command == Command::update)
    Keys(request.body, {"role", "id", "success", "error"});
  else
    throw Status::unknown_command;
  for (const auto& pair : tickets_)
    if (const auto control = pair.second.lock())
      for (auto& entry : control->external) {
        auto& state = entry.second;
        if (state.process != peer.process_id)
          continue;
        if (request.command != Command::subscribe && Text(request.body, "id") != state.id)
          continue;
        if (request.command == Command::subscribe) {
          if (state.done)
            continue;
          state.delivered = true;
          response.body = {{"id", Value(state.id)},
                           {"definition", Value(control->job.snapshot.definition().children("actions")[state.index].Save())},
                           {"timeout_ms", Value(static_cast<int64_t>(state.deadline - milliseconds_()))}};
        } else if (request.command == Command::get)
          response.body = {{"cancelled", Value(state.done || control->cancelled)}};
        else {
          const auto error = As<int64_t>(request.body.at("error"));
          if (error < 0 || error > MAXDWORD)
            throw Status::invalid;
          if (!state.done) {
            state.done = true;
            state.success = As<bool>(request.body.at("success"));
            state.error = static_cast<DWORD>(error);
          }
        }
        return response;
      }
  if (request.command != Command::subscribe)
    throw Status::not_found;
  return response;
}
}  // namespace service
}  // namespace backup
