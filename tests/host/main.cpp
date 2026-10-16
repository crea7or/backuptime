#include "stdafx.h"

#include <sddl.h>

#include <atomic>
#include <chrono>
#include <deque>
#include <filesystem>
#include <fstream>
#include <future>
#include <iostream>
#include <mutex>
#include <set>
#include <stdexcept>
#include <thread>

#include "../../contracts/build_identity.h"
#include "../../service/deployment_state.h"
#include "../../service/migration_files.h"
#include "../../service/owner_runtime.h"
#include "../../service/scm_host.h"
#include "../../service/windows_host.h"
#include "../../service/windows_identity.h"

namespace {
namespace sv = backup::service;
namespace ct = backup::contracts;
namespace dm = backup::domain;
namespace en = backup::engine;
using Value = picojson::value;
using Object = picojson::object;
using Array = picojson::array;
using Command = ct::Command;
using Status = ct::Status;
const ct::CallerIdentity alice{"S-1-5-21-1001"}, bob{"S-1-5-21-1002"};
const std::wstring worker_path = L"C:\\protected\\BackUp.Worker.exe";
std::atomic<size_t> checks{0};

void Check(bool condition, const char* message) {
  ++checks;
  if (!condition)
    throw std::runtime_error(message);
}

class Fixture {
 public:

  Fixture() {
    wchar_t path[MAX_PATH] = {};
    const auto relative = L"..\\..\\tests\\host-" + sv::Wide(sv::NewId());
    const DWORD size = GetFullPathNameW(relative.c_str(), MAX_PATH, path, nullptr);
    Check(size && size < MAX_PATH, "bounded absolute fixture");
    root_ = path;
    Check(CreateDirectoryW(root_.c_str(), nullptr) != FALSE, "exclusive host fixture");
  }

  ~Fixture() {
    std::error_code error;
    std::filesystem::remove_all(root_, error);
  }

  std::wstring root_;
};

std::string Read(const std::wstring& path) {
  std::ifstream file(path, std::ios::binary);
  Check(file.good(), "read fixture");
  return {std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
}

void Write(const std::wstring& path, const std::string& bytes) {
  std::ofstream file(path, std::ios::binary);
  file << bytes;
  file.close();
  Check(!file.fail(), "write fixture");
}

sv::CoordinatorState Disk(const std::wstring& root) {
  sv::CoordinatorState state;
  Check(sv::LoadState(Read(root + L"\\state\\coordinator.json"), &state), "persisted state valid");
  return state;
}

dm::Definition Definition(dm::Kind kind, Object fields = {}) {
  fields["type"] = Value(static_cast<int64_t>(kind));
  dm::Definition value;
  Check(dm::Definition::Load(fields, &value), "definition fixture");
  return value;
}

dm::OwnedSchedule Owned(const std::vector<dm::Definition>& actions, const ct::CallerIdentity& owner = alice) {
  Array values;
  std::vector<std::string> ids;
  for (const auto& action : actions) {
    values.emplace_back(action.Save());
    ids.push_back(sv::NewId());
  }
  auto definition = Definition(dm::Kind::schedule, {{"actions", Value(values)}, {"events", Value(Array{})}, {"active", Value(true)}});
  dm::OwnedSchedule schedule;
  Check(dm::OwnedSchedule::ImportLegacy(definition, owner, sv::NewId(), ids, "", false, &schedule) == ct::Result::ok, "owner fixture");
  auto json = schedule.Save();
  json["definition"] = Value(definition.Save());
  Check(dm::OwnedSchedule::Load(json, &schedule), "enabled owner fixture");
  return schedule;
}

sv::JobRecord Job(const std::vector<dm::Definition>& actions, const ct::CallerIdentity& owner = alice) {
  sv::JobRecord job;
  job.job_id = sv::NewId();
  job.snapshot = Owned(actions, owner);
  job.trigger = {job.snapshot.identity().schedule_id, 1, -1, 30000000, {}};
  return job;
}

sv::TaskFacts Facts(const std::string& owner = alice.sid) {
  sv::TaskFacts facts;
  facts.owner_sid = owner;
  facts.enabled = facts.demand = facts.least_privilege = facts.protected_task = facts.parallel = facts.conditions_clear = facts.unlimited =
      true;
  facts.actions = 1;
  facts.executable = worker_path;
  facts.arguments = L"--ticket $(Arg0)";
  facts.directory = L"C:\\protected";
  return facts;
}

struct Peer {
  explicit Peer(const ct::CallerIdentity& owner = alice, DWORD session = 0) {
    static std::atomic<DWORD> next{100};
    auto raw = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    Check(raw != nullptr, "peer lifetime event");
    value.process.reset(raw, CloseHandle);
    value.caller = owner;
    value.session_id = session;
    value.process_id = ++next;
  }

  void Exit() {
    Check(SetEvent(value.process.get()) != FALSE, "peer exited");
  }

  sv::PipePeer value;
};

struct TaskControl {
  bool finished = false;
  size_t stops = 0;
  std::string ticket, owner;
  DWORD process_id = 0;
  std::shared_ptr<void> process;
  std::function<bool()> finished_probe;
};

class Task : public sv::TaskRun {
 public:

  explicit Task(std::shared_ptr<TaskControl> control) : control_(std::move(control)) {
  }

  bool Finished() override {
    if (control_->finished_probe && control_->finished_probe())
      control_->finished = true;
    return control_->finished;
  }

  void Stop() override {
    ++control_->stops;
    control_->finished = true;
    if (control_->process)
      SetEvent(control_->process.get());
  }

 private:

  std::shared_ptr<TaskControl> control_;
};

class Platform : public sv::OwnerPlatform {
 public:

  bool Inspect(const std::string& owner, sv::TaskFacts* output) override {
    ++inspections_;
    if (!inspect_) {
      SetLastError(ERROR_LOGON_FAILURE);
      return false;
    }
    *output = facts_;
    output->owner_sid = owner;
    return true;
  }

  std::unique_ptr<sv::TaskRun> Launch(const std::string& owner, const std::string& ticket) override {
    ++launches_;
    if (!launch_) {
      SetLastError(ERROR_LOGON_FAILURE);
      return {};
    }
    auto control = std::make_shared<TaskControl>();
    control->ticket = ticket;
    control->owner = owner;
    tasks_.push_back(control);
    return std::make_unique<Task>(std::move(control));
  }

  bool Quiesce(const std::string& owner) override {
    ++recoveries_;
    if (!quiesce_)
      return false;
    for (auto& control : tasks_)
      if (control->owner == owner) {
        control->finished = true;
        if (control->process)
          SetEvent(control->process.get());
      }
    return true;
  }

  bool Verify(const sv::PipePeer& peer, sv::PeerRole role, const std::string& owner) override {
    if (!verify_ || !peer.process || peer.caller.sid != owner || peer.caller.elevated_administrator ||
        (role == sv::PeerRole::session && (!peer.session_id || !active_sessions_.count(peer.session_id))))
      return false;
    if (role == sv::PeerRole::worker)
      for (auto& control : tasks_) {
        if (control->owner == owner && (!control->process || control->process_id == peer.process_id)) {
          control->process = peer.process;
          control->process_id = peer.process_id;
          break;
        }
      }
    return true;
  }

  bool Power(const dm::Definition&) override {
    ++powers_;
    if (on_power_)
      on_power_();
    return true;
  }

  void FinishAll() {
    for (auto& control : tasks_) {
      control->finished = true;
      if (control->process)
        SetEvent(control->process.get());
    }
  }

  sv::TaskFacts facts_ = Facts();
  bool inspect_ = true, launch_ = true, quiesce_ = true, verify_ = true;
  size_t inspections_ = 0, launches_ = 0, recoveries_ = 0, powers_ = 0;
  std::vector<std::shared_ptr<TaskControl>> tasks_;
  std::set<DWORD> active_sessions_{1, 2};
  std::function<void()> on_power_;
};

ct::Response Send(sv::OwnerBroker& broker, const sv::PipePeer& peer, Command command, Object body = {}) {
  if (command == Command::run && !body.count("deadline"))
    body["deadline"] = Value(static_cast<int64_t>(GetTickCount64() + 30000));
  return broker.Handle(peer, ct::Serialize({sv::NewId(), command, std::move(body)}));
}

Object Binding(const std::string& ticket) {
  return {{"role", Value(std::string("worker"))}, {"ticket", Value(ticket)}};
}

Object Session() {
  return {{"role", Value(std::string("session"))}};
}

ct::Response Fetch(sv::OwnerBroker& broker, const Peer& peer, const Platform& platform) {
  return Send(broker, peer.value, Command::get_job, Binding(platform.tasks_.back()->ticket));
}

class Clock : public sv::Clock {
 public:

  int64_t Minute() override {
    return 30000000;
  }
};

class Store : public sv::CoordinatorStore {
 public:

  explicit Store(const std::wstring& path, file_ops::Observer observer = {}) : CoordinatorStore(path, std::move(observer)) {
  }

  bool fail_ = false;

 protected:

  BOOL Flush(HANDLE file) override {
    if (fail_) {
      SetLastError(ERROR_WRITE_FAULT);
      return FALSE;
    }
    return CoordinatorStore::Flush(file);
  }
};

void TestPolicies() {
  Check(sv::IsServingState(SERVICE_RUNNING, false) && !sv::IsServingState(SERVICE_STOP_PENDING, false) &&
            sv::IsServingState(SERVICE_STOP_PENDING, true) && !sv::IsServingState(SERVICE_START_PENDING, true) &&
            !sv::IsServingState(SERVICE_STOPPED, true),
        "only existing owner/session clients may drain a verified stopping service");
  auto good = Facts();
  Check(sv::ValidTask(good, alice.sid, worker_path), "valid fixed least privilege task");
  for (int index = 0; index < 12; ++index) {
    auto bad = good;
    if (index == 0)
      bad.owner_sid = bob.sid;
    if (index == 1)
      bad.enabled = false;
    if (index == 2)
      bad.demand = false;
    if (index == 3)
      bad.least_privilege = false;
    if (index == 4)
      bad.protected_task = false;
    if (index == 5)
      bad.actions = 2;
    if (index == 6)
      bad.triggers = 1;
    if (index == 7)
      bad.executable = L"C:\\untrusted.exe";
    if (index == 8)
      bad.arguments = L"--execute $(Arg0)";
    if (index == 9)
      bad.parallel = false;
    if (index == 10)
      bad.conditions_clear = false;
    if (index == 11)
      bad.unlimited = false;
    Check(!sv::ValidTask(bad, alice.sid, worker_path), "task policy rejects unsafe field");
  }
  Check(!sv::ValidTask(good, "S-1-5-18", worker_path), "system cannot be execution owner");
  good.logon = ct::LogonMode::interactive;
  Check(!sv::EligibleTask(good, nullptr), "offline interactive enrollment blocked");
  good.signed_in = true;
  Check(sv::EligibleTask(good, nullptr), "signed-in enrollment explicit");
  good.logon = ct::LogonMode::s4u;
  auto file = Job({Definition(dm::Kind::remove, {{"source_folders", Value(Array{})}})});
  auto pause = Job({Definition(dm::Kind::pause)});
  Check(!sv::EligibleTask(good, &file) && sv::EligibleTask(good, &pause) && !sv::EligibleTask(good, nullptr),
        "s4u never supplies network/efs/file readiness");
  Platform platform;
  sv::OwnerBroker broker(platform, worker_path);
  platform.facts_.display_name = "fixture\\alice";
  Check(broker.Ready(alice.sid), "ready enrolled owner");
  Check(broker.OwnerStatus(alice.sid).at("display_name").get<std::string>() == "fixture\\alice",
        "validated task principal supplies owner display name");
  platform.facts_.least_privilege = false;
  Check(!broker.Ready(alice.sid) && GetLastError() == ERROR_ACCESS_DENIED, "unsafe task readiness is explicit");
  Check(!broker.OwnerStatus(alice.sid).count("display_name"), "invalid task cannot retain cached principal presentation");
  platform.facts_ = Facts();
  platform.inspect_ = false;
  Check(!broker.Ready(alice.sid) && GetLastError() == ERROR_LOGON_FAILURE, "credential/task lookup fails without fallback");

  const auto trusted = std::set<std::string>{"S-1-5-18", "S-1-5-32-544"};
  const std::vector<std::pair<std::wstring, bool>> descriptors{{L"O:SYD:P(A;;FA;;;SY)(A;;FA;;;BA)(A;;FR;;;AU)", true},
                                                               {L"O:SYD:P(A;;FA;;;SY)(A;;FW;;;AU)", false},
                                                               {L"O:AUD:P(A;;FR;;;AU)", false},
                                                               {L"O:SYD:NO_ACCESS_CONTROL", false},
                                                               {L"O:SYD:P(A;;WD;;;AU)", false},
                                                               {L"O:SYD:P(A;;WO;;;AU)", false},
                                                               {L"O:SYD:P(A;;SD;;;AU)", false},
                                                               {L"O:SYD:P(A;;0x40;;;AU)", false}};
  for (const auto& item : descriptors) {
    PSECURITY_DESCRIPTOR descriptor = nullptr;
    Check(ConvertStringSecurityDescriptorToSecurityDescriptorW(item.first.c_str(), SDDL_REVISION_1, &descriptor, nullptr),
          "security fixture parse");
    const bool result = sv::TrustedDescriptor(descriptor, true, trusted);
    LocalFree(descriptor);
    Check(result == item.second, "trusted ownership and writer ACL policy");
  }
  sv::HostConfig config;
  config.broker_sid = "S-1-5-19";
  Object policy{{"schema_version", Value(int64_t{1})},
                {"broker_sid", Value(config.broker_sid)},
                {"owners", Value(Array{Value(Object{{"owner_sid", Value(alice.sid)}})})},
                {"power_grants", Value(Array{})}};
  Check(sv::ParseHostConfig(Value(policy).serialize(), &config) && config.tasks.size() == 1 &&
            config.tasks.at(alice.sid) == L"\\CEZEO\\BackUpTime\\" + sv::Wide(alice.sid),
        "protected config derives fixed owner task path");
  for (int index = 0; index < 8; ++index) {
    auto bad = policy;
    if (index == 0)
      bad["schema_version"] = Value(true);
    if (index == 1)
      bad["broker_sid"] = Value(bob.sid);
    if (index == 2)
      bad["password"] = Value(std::string("must not be accepted"));
    if (index == 3)
      bad["owners"] = Value(true);
    if (index == 4)
      bad["owners"].get<Array>().push_back(bad["owners"].get<Array>()[0]);
    if (index == 5)
      bad["owners"].get<Array>()[0] = Value(Object{{"owner_sid", Value(std::string("S-1-5-18"))}});
    if (index == 6)
      bad["owners"].get<Array>()[0].get<Object>()["administrator"] = Value(true);
    if (index == 7)
      bad["power_grants"] = Value(Array{Value(Object{})});
    Check(!sv::ParseHostConfig(Value(bad).serialize(), &config) && config.tasks.size() == 1 && config.tasks.count(alice.sid),
          "invalid/credential/privilege config leaves prior policy intact");
  }
  const auto capability = sv::NewCapability();
  Check(sv::IsCapability(capability) && sv::NewCapability() != capability && !sv::IsCapability(sv::NewId()),
        "256-bit capabilities use bounded strict encoding");
  Fixture fixture;
  sv::ProtectedPaths pins;
  Check(!pins.Pin(fixture.root_, true, {}), "untrusted directory owner fails before service activation");
  HANDLE raw = nullptr;
  Check(OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &raw), "query-only token fixture");
  ct::CallerIdentity current;
  DWORD error = 0;
  const bool queried = sv::ReadTokenIdentity(raw, &current, &error);
  CloseHandle(raw);
  Check(queried && ct::IsOwnerSid(current.sid), "token authentication needs no duplication authority");
  Check(!sv::ActiveSession(bob.sid, 0), "service session is never a UI target");
  std::cout << "host task/acl/token/enrollment policies passed\n";
}

void TestWorkerProtocol() {
  Fixture fixture;
  Platform platform;
  sv::OwnerBroker broker(platform, worker_path);
  auto job = Job({Definition(dm::Kind::pause)});
  auto worker = broker.Prepare(job, fixture.root_ + L"\\file-actions.lease");
  Check(worker && platform.launches_ == 0, "prepare has no task effects");
  Check(worker->Start() && platform.launches_ == 1, "launch occurs after worker start");
  Peer peer, foreign(bob);
  const auto ticket = platform.tasks_[0]->ticket;
  Check(Send(broker, foreign.value, Command::get_job, Binding(ticket)).status == Status::not_found, "foreign ticket rejected");
  Check(Send(broker, peer.value, Command::get_job, Binding(sv::NewId())).status == Status::not_found, "unknown ticket rejected");
  auto response = Fetch(broker, peer, platform);
  Check(response.status == Status::ok && response.body.count("job") && response.body.count("lease"), "bound snapshot delivered");
  sv::JobRecord received;
  Check(sv::DecodeJob(response.body.at("job"), &received) && received.job_id == job.job_id, "job envelope retains immutable identity");
  auto heartbeat = Binding(ticket);
  heartbeat["progress"] = Value(Object{{"index", Value(int64_t{0})},
                                       {"code", Value(int64_t{0})},
                                       {"error", Value(int64_t{0})},
                                       {"source", Value(std::string("owned-source"))},
                                       {"target", Value(std::string("owned-target"))},
                                       {"stage", Value(std::string("copy"))}});
  Check(Send(broker, peer.value, Command::subscribe, heartbeat).status == Status::ok &&
            broker.Progress(job.job_id).at("source").get<std::string>() == "owned-source",
        "pinned worker heartbeat publishes bounded live report");
  auto bad_heartbeat = heartbeat;
  bad_heartbeat["progress"].get<Object>()["index"] = Value(int64_t{1});
  Check(Send(broker, peer.value, Command::subscribe, bad_heartbeat).status == Status::invalid &&
            broker.Progress(job.job_id).at("index").get<int64_t>() == 0,
        "invalid live action index preserves prior report");
  Peer unrelated;
  Check(Send(broker, unrelated.value, Command::subscribe, heartbeat).status == Status::not_found,
        "same-owner substitute cannot publish progress");
  Peer substitute;
  Check(Send(broker, substitute.value, Command::get_job, Binding(ticket)).status == Status::not_found,
        "same owner cannot replace pinned worker PID");
  auto spoof = Binding(ticket);
  spoof["owner_sid"] = Value(bob.sid);
  Check(Send(broker, peer.value, Command::get_job, spoof).status == Status::invalid, "worker ownership fields forbidden");
  auto elevated = peer.value;
  elevated.caller.elevated_administrator = true;
  Check(Send(broker, elevated, Command::get_job, Binding(ticket)).status == Status::not_found, "elevated worker denied");
  platform.verify_ = false;
  Check(Fetch(broker, peer, platform).status == Status::not_found, "image/token verification required every request");
  platform.verify_ = true;
  auto completed = received;
  completed.status = sv::JobStatus::succeeded;
  completed.result.success = true;
  completed.result.actions.push_back({true});
  auto body = Binding(ticket);
  body["job"] = sv::EncodeJob(completed);
  auto wrong = body;
  auto other_job = completed;
  other_job.snapshot = Owned({Definition(dm::Kind::pause)}, bob);
  other_job.trigger.schedule_id = other_job.snapshot.identity().schedule_id;
  wrong["job"] = sv::EncodeJob(other_job);
  Check(Send(broker, peer.value, Command::update, wrong).status == Status::invalid, "foreign result cannot alter snapshot");
  Check(Send(broker, peer.value, Command::update, body).status == Status::ok, "verified result accepted");
  Check(!worker->Finished(), "result receipt alone is not process termination");
  platform.FinishAll();
  Check(worker->Finished() && worker->Join().success, "result delivered only after task/process termination");

  auto cancelled = broker.Prepare(job, fixture.root_ + L"\\file-actions.lease");
  Check(cancelled && cancelled->Start(), "late cancelled worker fixture");
  cancelled->Cancel();
  Peer late;
  Check(Fetch(broker, late, platform).status == Status::not_found, "cancelled-before-connect worker cannot fetch executable snapshot");
  platform.FinishAll();
  Check(cancelled->Finished() && cancelled->Join().cancelled, "late worker terminates without execution");
  platform.launch_ = false;
  auto failure = broker.Prepare(job, fixture.root_ + L"\\file-actions.lease");
  Check(failure && failure->Start() && failure->Finished() && failure->Join().error == ERROR_LOGON_FAILURE,
        "launch credentials error retained as terminal outcome");
  platform.launch_ = true;
  platform.facts_.arguments = L"arbitrary";
  Check(!broker.Prepare(job, fixture.root_ + L"\\file-actions.lease"), "task revalidated before admission");
  std::cout << "host capabilities primary worker binding results and launch failures passed\n";
}

void TestSessions() {
  Fixture fixture;
  Platform platform;
  uint64_t now = 100;
  sv::OwnerBroker broker(platform, worker_path, {}, [&] {
    return now;
  });
  auto job = Job({Definition(dm::Kind::message, {{"info", Value(std::string("owner message"))}})});
  auto worker = broker.Prepare(job, fixture.root_ + L"\\file-actions.lease");
  Check(worker && worker->Start(), "session worker fixture");
  Peer peer, owner_ui(alice, 1), other_ui(bob, 1), second_ui(alice, 2);
  Check(Fetch(broker, peer, platform).status == Status::ok, "session worker authenticated");
  Check(Send(broker, owner_ui.value, Command::hello, Session()).status == Status::ok &&
            Send(broker, other_ui.value, Command::hello, Session()).status == Status::ok &&
            Send(broker, second_ui.value, Command::hello, Session()).status == Status::ok,
        "distinct authenticated session registration");
  Peer duplicate(alice, 1);
  Check(Send(broker, duplicate.value, Command::hello, Session()).status == Status::busy, "duplicate same-session agent excluded");
  const auto ticket = platform.tasks_[0]->ticket;
  auto request = Binding(ticket);
  request["index"] = Value(int64_t{0});
  auto pending = Send(broker, peer.value, Command::run, request);
  Check(pending.status == Status::ok && !pending.body.at("done").get<bool>(), "message queued to one active owner session");
  Check(Send(broker, other_ui.value, Command::subscribe, Session()).body.empty() &&
            Send(broker, second_ui.value, Command::subscribe, Session()).body.empty(),
        "no other-owner or second-session fanout");
  auto delivery = Send(broker, owner_ui.value, Command::subscribe, Session());
  auto repeated = Send(broker, owner_ui.value, Command::subscribe, Session());
  Check(delivery.status == Status::ok && delivery.body.at("id").get<std::string>() == repeated.body.at("id").get<std::string>() &&
            delivery.body.at("definition").serialize() == repeated.body.at("definition").serialize(),
        "lost delivery reply repeats stable request");
  auto ack = Session();
  ack["id"] = delivery.body.at("id");
  ack["success"] = Value(true);
  ack["error"] = Value(int64_t{0});
  Check(Send(broker, other_ui.value, Command::update, ack).status == Status::not_found, "foreign UI cannot acknowledge owner action");
  Check(Send(broker, owner_ui.value, Command::update, ack).status == Status::ok &&
            Send(broker, peer.value, Command::run, request).body.at("success").get<bool>(),
        "session outcome routes back to correct worker");
  platform.FinishAll();
  Check(worker->Finished(), "session fixture terminated");

  auto offline_worker = broker.Prepare(job, fixture.root_ + L"\\file-actions.lease");
  Check(offline_worker && offline_worker->Start(), "offline worker");
  Peer offline_peer;
  Check(Fetch(broker, offline_peer, platform).status == Status::ok, "offline peer binding");
  now += 3100;
  auto offline = Binding(platform.tasks_.back()->ticket);
  offline["index"] = Value(int64_t{0});
  const auto denied = Send(broker, offline_peer.value, Command::run, offline);
  Check(denied.status == Status::ok && denied.body.at("done").get<bool>() && !denied.body.at("success").get<bool>() &&
            denied.body.at("error").get<int64_t>() == ERROR_NO_SUCH_LOGON_SESSION,
        "offline notification fails explicitly");
  platform.FinishAll();

  Check(Send(broker, owner_ui.value, Command::hello, Session()).status == Status::ok, "session reconnect");
  auto cancelled_worker = broker.Prepare(job, fixture.root_ + L"\\file-actions.lease");
  Check(cancelled_worker && cancelled_worker->Start(), "cancelled session fixture");
  Peer cancelled_peer;
  Check(Fetch(broker, cancelled_peer, platform).status == Status::ok, "cancelled peer binding");
  auto cancel_request = Binding(platform.tasks_.back()->ticket);
  cancel_request["index"] = Value(int64_t{0});
  Check(!Send(broker, cancelled_peer.value, Command::run, cancel_request).body.at("done").get<bool>(), "request initially pending");
  auto shown = Send(broker, owner_ui.value, Command::subscribe, Session());
  cancelled_worker->Cancel();
  auto poll = Session();
  poll["id"] = shown.body.at("id");
  Check(Send(broker, owner_ui.value, Command::get, poll).body.at("cancelled").get<bool>(), "worker cancellation closes session request");
  platform.FinishAll();
  std::cout << "host owner-session selection isolation delivery retry offline and cancellation passed\n";
}

void TestPowerAndRecovery() {
  Fixture fixture;
  Platform platform;
  Clock clock;
  sv::DeviceProvider devices;
  Store store(fixture.root_);
  auto schedule = Owned({Definition(dm::Kind::power, {{"operation", Value(int64_t{2})}})});
  sv::JobRecord prototype;
  prototype.snapshot = schedule;
  sv::PowerGrant grant{alice.sid,
                       schedule.identity().schedule_id,
                       schedule.action_ids()[0],
                       sv::ActionDigest(schedule.definition().children("actions")[0]),
                       1};
  Check(sv::AllowsPower({grant}, prototype, 0), "exact admin grant");
  auto changed = grant;
  ++changed.revision;
  Check(!sv::AllowsPower({changed}, prototype, 0), "revision grant cannot transfer");
  changed = grant;
  changed.owner_sid = bob.sid;
  Check(!sv::AllowsPower({changed}, prototype, 0), "owner grant cannot transfer");
  changed = grant;
  changed.digest[0] = changed.digest[0] == '0' ? '1' : '0';
  Check(!sv::AllowsPower({changed}, prototype, 0), "changed definition cannot reuse grant");
  Check(!sv::AllowsPower({}, prototype, 0), "power disabled by default");
  sv::OwnerBroker broker(platform, worker_path, {grant});
  sv::Coordinator coordinator(store, broker, clock, devices);
  Check(coordinator.Start() && coordinator.Put(alice, schedule, 0) == sv::CoordinatorResult::ok &&
            coordinator.Run(alice, schedule.identity().schedule_id) == sv::CoordinatorResult::ok && coordinator.Pump(),
        "power accepted snapshot fixture");
  Peer peer;
  const auto fetch = Fetch(broker, peer, platform);
  Check(fetch.status == Status::ok, "power worker verified");
  const auto id = coordinator.Jobs(alice)[0].job_id;
  broker.SetPowerAdmission([&](const std::string& job, size_t index) {
    return coordinator.AdmitPower(job, index);
  });
  platform.on_power_ = [&] {
    const auto persisted = Disk(fixture.root_);
    Check(persisted.jobs.at(id).power_intents == std::vector<std::string>{schedule.action_ids()[0]},
          "power intent persisted before backend call");
  };
  auto body = Binding(platform.tasks_.back()->ticket);
  body["index"] = Value(int64_t{0});
  auto result = Send(broker, peer.value, Command::run, body);
  Check(result.status == Status::ok && result.body.at("success").get<bool>() && platform.powers_ == 1,
        "approved power backend called once");
  Check(Send(broker, peer.value, Command::run, body).body.at("success").get<bool>() && platform.powers_ == 1 &&
            !coordinator.AdmitPower(id, 0),
        "lost power response never replays native effect");
  auto state = Disk(fixture.root_);
  std::string encoded;
  Check(sv::SaveState(state, &encoded), "power state encoding");
  for (int variant = 0; variant < 3; ++variant) {
    auto bad = state;
    if (variant == 0)
      bad.jobs.at(id).power_intents.push_back(schedule.action_ids()[0]);
    if (variant == 1)
      bad.jobs.at(id).power_intents[0] = sv::NewId();
    if (variant == 2)
      bad.jobs.at(id).power_intents[0] = "spoof";
    sv::CoordinatorState output;
    Check(sv::SaveState(bad, &encoded) && !sv::LoadState(encoded, &output), "power replay ledger rejects corrupt identities");
  }
  platform.FinishAll();
  Check(coordinator.Stop(), "power fixture joined and persisted");

  // Fresh accepted job: a storage fault must prevent the privileged effect.
  Fixture failure_fixture;
  Store failing(failure_fixture.root_);
  Platform failure_platform;
  sv::DeviceProvider failure_devices;
  sv::OwnerBroker failure_broker(failure_platform, worker_path, {grant});
  sv::Coordinator failure_coordinator(failing, failure_broker, clock, failure_devices);
  Check(failure_coordinator.Start() && failure_coordinator.Put(alice, schedule, 0) == sv::CoordinatorResult::ok &&
            failure_coordinator.Run(alice, schedule.identity().schedule_id) == sv::CoordinatorResult::ok && failure_coordinator.Pump(),
        "power fault fixture");
  Peer failure_peer;
  Check(Fetch(failure_broker, failure_peer, failure_platform).status == Status::ok, "power fault peer");
  failure_broker.SetPowerAdmission([&](const std::string& job, size_t index) {
    return failure_coordinator.AdmitPower(job, index);
  });
  auto fault_request = Binding(failure_platform.tasks_.back()->ticket);
  fault_request["index"] = Value(int64_t{0});
  failing.fail_ = true;
  auto denied = Send(failure_broker, failure_peer.value, Command::run, fault_request);
  Check(denied.status == Status::ok && !denied.body.at("success").get<bool>() && failure_platform.powers_ == 0 &&
            Disk(failure_fixture.root_).jobs.begin()->second.power_intents.empty(),
        "unpublished power intent never reaches backend");
  failing.fail_ = false;
  failure_platform.FinishAll();
  Check(failure_coordinator.Stop(), "fault worker joined");

  Platform recover;
  sv::OwnerBroker recovery(recover, worker_path);
  auto accepted = Job({Definition(dm::Kind::pause)});
  Check(!recovery.Recover(accepted, L"lease") && recover.recoveries_ == 1 && recover.launches_ == 0,
        "recovery stops validated old tasks without replay");
  recover.quiesce_ = false;
  bool rejected = false;
  try {
    recovery.Recover(accepted, L"lease");
  } catch (...) {
    rejected = true;
  }
  Check(rejected && recover.launches_ == 0, "unknown old worker lifetime blocks startup");
  std::cout << "host single-use power intent atomicity grants and fail-closed task recovery passed\n";
}

class Funnel {
 public:

  std::atomic_bool external_{false};

  struct Pending {
    ct::Request request;
    std::promise<ct::Response> response;
  };

  sv::OwnerExchange Exchange() {
    return [&](const ct::Request& request, ct::Response* response) {
      auto pending = std::make_shared<Pending>();
      pending->request = request;
      auto future = pending->response.get_future();
      {
        std::lock_guard<std::mutex> lock(mutex_);
        queue_.push_back(pending);
      }
      if (future.wait_for(std::chrono::seconds(3)) != std::future_status::ready)
        return false;
      *response = future.get();
      return true;
    };
  }

  bool Pump(sv::OwnerBroker& broker, const sv::PipePeer& peer) {
    std::shared_ptr<Pending> pending;
    {
      std::lock_guard<std::mutex> lock(mutex_);
      if (queue_.empty())
        return false;
      pending = queue_.front();
      queue_.pop_front();
    }
    pending->response.set_value(broker.Handle(peer, ct::Serialize(pending->request)));
    if (pending->request.command == Command::run)
      external_.store(true);
    return true;
  }

 private:

  std::mutex mutex_;
  std::deque<std::shared_ptr<Pending>> queue_;
};

void TestOwnerEngine() {
  for (bool profile_failure : {false, true}) {
    Fixture fixture;
    const auto source = fixture.root_ + L"\\source", target = fixture.root_ + L"\\target";
    Check(CreateDirectoryW(source.c_str(), nullptr) && CreateDirectoryW(target.c_str(), nullptr), "owner file fixtures");
    Write(source + L"\\source.txt", "original source bytes");
    Write(target + L"\\extra.txt", "target extra");
    const auto folder = [](const std::wstring& path) {
      return Definition(dm::Kind::folder, {{"alias", Value(sv::Utf8(path))}, {"filters", Value(Array{})}, {"sub_folders", Value(true)}});
    };
    auto sync = Definition(dm::Kind::sync,
                           {{"source_folders", Value(Array{Value(folder(source).Save())})},
                            {"destination_folders", Value(Array{Value(folder(target).Save())})}});
    Platform platform;
    Clock clock;
    sv::DeviceProvider devices;
    Store store(fixture.root_);
    sv::OwnerBroker broker(platform, worker_path);
    sv::Coordinator coordinator(store, broker, clock, devices);
    auto schedule = Owned({sync});
    Check(coordinator.Start() && coordinator.Put(alice, schedule, 0) == sv::CoordinatorResult::ok &&
              coordinator.Run(alice, schedule.identity().schedule_id) == sv::CoordinatorResult::ok && coordinator.Pump(),
          "accepted owner native engine fixture");
    Peer peer;
    Funnel funnel;
    const auto ticket = platform.tasks_.back()->ticket;
    const auto exchange = funnel.Exchange();
    std::atomic<size_t> runtimes{0};
    auto task = std::async(std::launch::async, [&] {
      return sv::RunOwner(
          ticket,
          alice.sid,
          exchange,
          [&] {
            ++runtimes;
            return std::make_unique<sv::OwnerRuntime>(L"C:\\qualified\\7z.dll", ticket, exchange);
          },
          [&] {
            return profile_failure ? DWORD(ERROR_BAD_PROFILE) : DWORD(ERROR_SUCCESS);
          });
    });
    const auto until = GetTickCount64() + 10000;
    while (task.wait_for(std::chrono::milliseconds(1)) != std::future_status::ready && GetTickCount64() < until) {
      funnel.Pump(broker, peer.value);
      coordinator.Pump();
    }
    const bool ready = task.wait_for(std::chrono::milliseconds(0)) == std::future_status::ready;
    if (!ready)
      platform.FinishAll();
    Check(ready, "bounded owner engine/control transport");
    const auto result = task.get();
    platform.FinishAll();
    Check(coordinator.Pump(), "durable owner outcome");
    const auto jobs = coordinator.Jobs(alice);
    Check(jobs.size() == 1, "one owner job retained");
    if (profile_failure)
      Check(result == ERROR_BAD_PROFILE && runtimes == 0 && jobs[0].status == sv::JobStatus::failed &&
                jobs[0].result.error == ERROR_BAD_PROFILE && Read(target + L"\\extra.txt") == "target extra" &&
                GetFileAttributesW((target + L"\\source.txt").c_str()) == INVALID_FILE_ATTRIBUTES,
            "profile failure launches no file runtime and retains native error");
    else
      Check(result == 0 && runtimes == 1 && jobs[0].status == sv::JobStatus::succeeded &&
                Read(target + L"\\source.txt") == "original source bytes" &&
                GetFileAttributesW((target + L"\\extra.txt").c_str()) == INVALID_FILE_ATTRIBUTES,
            "verified owner executes production leased sync and publishes outcome");
    Check(Read(source + L"\\source.txt") == "original source bytes" && coordinator.Stop(), "source retained and owner engine joined");
  }
  std::cout << "host owner engine lease/sync/result and profile-failure isolation passed\n";
}

class Cancel : public en::Cancellation {
 public:

  bool IsCancelled() const override {
    return value_;
  }

  bool value_ = false;
};

void TestCoordinatedOwnerStop() {
  for (int kind = 0; kind < 3; ++kind) {
    Fixture fixture;
    Platform platform;
    Clock clock;
    sv::DeviceProvider devices;
    Store store(fixture.root_);
    const auto source = fixture.root_ + L"\\source", target = fixture.root_ + L"\\target";
    Check(CreateDirectoryW(source.c_str(), nullptr) && CreateDirectoryW(target.c_str(), nullptr), "shutdown file fixtures");
    Write(source + L"\\source.txt", "source to preserve");
    Write(target + L"\\source.txt", "previous target");
    Write(target + L"\\extra.txt", "extra to preserve");
    const auto folder = [](const std::wstring& path) {
      return Definition(dm::Kind::folder, {{"alias", Value(sv::Utf8(path))}, {"filters", Value(Array{})}, {"sub_folders", Value(true)}});
    };
    dm::Definition action = kind == 0   ? Definition(dm::Kind::sync,
                                                     {{"source_folders", Value(Array{Value(folder(source).Save())})},
                                                      {"destination_folders", Value(Array{Value(folder(target).Save())})}})
                            : kind == 1 ? Definition(dm::Kind::pause, {{"milliseconds", Value(int64_t{10000})}})
                                        : Definition(dm::Kind::message, {{"info", Value(std::string("bounded fixture"))}});
    sv::OwnerBroker broker(platform, worker_path);
    sv::Coordinator coordinator(store, broker, clock, devices);
    const auto schedule = Owned({action});
    Check(coordinator.Start() && coordinator.Put(alice, schedule, 0) == sv::CoordinatorResult::ok &&
              coordinator.Run(alice, schedule.identity().schedule_id) == sv::CoordinatorResult::ok && coordinator.Pump(),
          "shutdown accepted owner");
    Peer peer, session(alice, 1);
    Funnel funnel;
    const auto exchange = funnel.Exchange();
    Check(Send(broker, session.value, Command::hello, Session()).status == Status::ok, "shutdown prompt session");
    broker.SetDrain([&] {
      funnel.Pump(broker, peer.value);
    });
    const auto ticket = platform.tasks_.back()->ticket;
    std::atomic_bool reached{false};

    class Runtime : public sv::OwnerRuntime {
     public:

      Runtime(std::string capability, sv::OwnerExchange channel, std::atomic_bool& ready, int mode)
          : OwnerRuntime(L"C:\\archive.dll", std::move(capability), std::move(channel)), ready_(ready), mode_(mode) {
      }

      void Emit(const en::Report& report) override {
        OwnerRuntime::Emit(report);
        if (mode_ == 1 && report.code == en::EventCode::action_started)
          ready_.store(true);
      }

      void Checkpoint(size_t, file_ops::Checkpoint point, const std::wstring&) override {
        if (mode_ != 0 || point != file_ops::Checkpoint::temporary_copied)
          return;
        ready_.store(true);
        const auto until = GetTickCount64() + 5000;
        while (!file_ops::Cancelled() && GetTickCount64() < until)
          std::this_thread::sleep_for(std::chrono::milliseconds(1));
      }

     private:

      std::atomic_bool& ready_;
      int mode_;
    };

    auto owner = std::async(std::launch::async, [&] {
      return sv::RunOwner(ticket, alice.sid, exchange, [&] {
        return std::make_unique<Runtime>(ticket, exchange, reached, kind);
      });
    });
    platform.tasks_.back()->finished_probe = [&] {
      if (owner.wait_for(std::chrono::milliseconds(0)) != std::future_status::ready)
        return false;
      SetEvent(peer.value.process.get());
      return true;
    };

    struct Cleanup {
      sv::Coordinator& coordinator;
      sv::OwnerBroker& broker;
      Platform& platform;

      ~Cleanup() {
        try {
          coordinator.Stop();
        } catch (...) {}
        broker.SetDrain({});
        for (auto& task : platform.tasks_)
          task->finished_probe = {};
        platform.FinishAll();
      }
    } cleanup{coordinator, broker, platform};

    const auto until = GetTickCount64() + 5000;
    while (!(kind == 2 ? funnel.external_.load() : reached.load()) && GetTickCount64() < until) {
      funnel.Pump(broker, peer.value);
      std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    Check(kind == 2 ? funnel.external_.load() : reached.load(), "worker reached transfer/wait/prompt before stop");
    const auto start = GetTickCount64();
    Check(coordinator.Stop() && GetTickCount64() - start < 3000, "stop drains private control channel while joining owner");
    Check(owner.wait_for(std::chrono::seconds(1)) == std::future_status::ready, "owner terminated before successful stop");
    for (auto& task : platform.tasks_)
      task->finished_probe = {};
    Check(owner.get() == ERROR_CANCELLED && coordinator.ActiveWorkers() == 0 &&
              coordinator.Jobs(alice)[0].status == sv::JobStatus::cancelled && Disk(fixture.root_).jobs.begin()->second.result.cancelled,
          "cancelled owner outcome durably published before stop success");
    Check(Read(source + L"\\source.txt") == "source to preserve" && Read(target + L"\\source.txt") == "previous target" &&
              Read(target + L"\\extra.txt") == "extra to preserve",
          "stop preserves source/old target and suppresses pruning");
  }
  std::cout << "host stop during staged sync pause and owner prompt passed\n";
}

void TestReadinessViews() {
  Fixture fixture;
  Platform platform;
  Clock clock;
  sv::DeviceProvider devices;
  Store store(fixture.root_);
  sv::OwnerBroker broker(platform, worker_path);
  sv::Coordinator coordinator(store, broker, clock, devices);
  Check(coordinator.Start() && coordinator.Put(alice, Owned({Definition(dm::Kind::pause)}), 0) == sv::CoordinatorResult::ok &&
            coordinator.Put(bob, Owned({Definition(dm::Kind::pause)}, bob), 0) == sv::CoordinatorResult::ok,
        "readiness owner fixtures");
  sv::IpcDispatcher dispatcher(coordinator);
  std::vector<std::string> queried;
  dispatcher.SetOwnerStatus([&](const std::string& owner) {
    queried.push_back(owner);
    return broker.OwnerStatus(owner);
  });
  auto send = [&](const ct::CallerIdentity& caller, Command command, Object body = {}) {
    return dispatcher.Handle(caller, ct::Serialize({sv::NewId(), command, std::move(body)}));
  };
  const auto before_queries = platform.inspections_;
  const auto hello = send(alice, Command::hello);
  Check(hello.status == Status::ok && hello.body.at("owner_status").get<Object>().at("ready").get<bool>() &&
            queried == std::vector<std::string>{alice.sid},
        "hello queries only authenticated owner's enrollment");
  Check(platform.inspections_ == before_queries, "UI readiness query performs no Task Scheduler lookup");
  queried.clear();
  const auto own = send(alice, Command::list);
  const auto& owners = own.body.at("owner_status").get<Object>();
  Check(own.status == Status::ok && owners.size() == 1 && owners.count(alice.sid) && !owners.count(bob.sid) &&
            queried == std::vector<std::string>{alice.sid},
        "ordinary readiness counts and IDs stay owner scoped");
  queried.clear();
  auto administrator = alice;
  administrator.elevated_administrator = true;
  Check(send(administrator, Command::list).body.at("owner_status").get<Object>().size() == 2 && queried.size() == 2,
        "elevated admin sees original owners' readiness");
  platform.inspect_ = false;
  Check(!broker.Ready(alice.sid), "trusted readiness refresh observes enrollment failure");
  queried.clear();
  const auto captured = send(alice, Command::list, {{"cursor", own.body.at("cursor")}});
  Check(captured.body.at("owner_status").serialize() == own.body.at("owner_status").serialize() && queried.empty(),
        "readiness pagination remains captured and consistent");
  const auto unavailable = send(alice, Command::hello);
  Check(!unavailable.body.at("owner_status").get<Object>().at("ready").get<bool>() &&
            unavailable.body.at("owner_status").get<Object>().at("error").get<int64_t>() == ERROR_LOGON_FAILURE,
        "failed enrollment is explicit in authorized status");
  Check(coordinator.Stop(), "readiness coordinator shutdown");
  std::cout << "host owner/admin readiness metadata isolation and snapshots passed\n";
}

void TestSessionAndProcessAdapters() {
  auto process = Definition(dm::Kind::execute,
                            {{"info", Value(std::string("C:\\owned\\app.exe"))}, {"arguments", Value(std::string("--safe fixture"))}});
  size_t executions = 0;
  sv::OwnerRuntime runtime(L"C:\\archive.dll", sv::NewId(), {}, [&](const dm::Definition& action, const en::Cancellation&) {
    ++executions;
    Check(action.Save().at("arguments").get<std::string>() == "--safe fixture", "process arguments passed only to owner executor");
    return true;
  });
  Cancel cancel;
  Check(runtime.ExternalAction(process, cancel) && executions == 1, "process routes to owner-only backend");
  cancel.value_ = true;
  Check(!runtime.ExternalAction(process, cancel) && executions == 1 && GetLastError() == ERROR_CANCELLED,
        "cancelled process never launches");
  auto accepted = Job({Definition(dm::Kind::pause)});
  std::atomic<size_t> constructed{0}, reports{0};
  sv::OwnerExchange pre_cancelled = [&](const ct::Request& packet, ct::Response* response) {
    response->status = Status::ok;
    if (packet.command == Command::get_job)
      response->body = {{"job", sv::EncodeJob(accepted)},
                        {"lease", Value(std::string("C:\\tests\\file-actions.lease"))},
                        {"job_schema", Value(int64_t{3})}};
    if (packet.command == Command::subscribe)
      response->body = {{"cancelled", Value(true)}};
    if (packet.command == Command::update) {
      sv::JobRecord cancelled;
      Check(sv::DecodeJob(packet.body.at("job"), &cancelled) && cancelled.result.cancelled && cancelled.result.actions.empty(),
            "prestart cancellation report");
      ++reports;
    }
    return true;
  };
  Check(sv::RunOwner(sv::NewCapability(),
                     alice.sid,
                     pre_cancelled,
                     [&]() -> std::unique_ptr<en::Runtime> {
                       ++constructed;
                       return {};
                     }) == ERROR_CANCELLED &&
            constructed == 0 && reports == 1,
        "remote cancellation is checked before runtime creation and native effects");
  auto message = Definition(dm::Kind::message, {{"info", Value(std::string("fixture"))}});
  Object request{{"id", Value(sv::NewId())}, {"definition", Value(message.Save())}, {"timeout_ms", Value(int64_t{1000})}};
  std::atomic<size_t> shown{0}, acknowledged{0};
  sv::OwnerExchange exchange = [&](const ct::Request& packet, ct::Response* response) {
    response->request_id = packet.request_id;
    response->status = Status::ok;
    if (packet.command == Command::get)
      response->body = {{"cancelled", Value(false)}};
    else if (packet.command == Command::update) {
      ++acknowledged;
      Check(packet.body.at("success").get<bool>(), "positive session outcome");
    }
    return true;
  };
  Check(sv::RunSessionAction(request,
                             exchange,
                             [&](const dm::Definition& action, DWORD timeout, const std::atomic_bool&) {
                               ++shown;
                               return action.kind() == dm::Kind::message && timeout == 1000;
                             }) &&
            shown == 1 && acknowledged == 1,
        "bounded session display and acknowledgement mocked");
  auto forbidden = request;
  forbidden["definition"] = Value(process.Save());
  Check(!sv::RunSessionAction(forbidden,
                              exchange,
                              [&](const dm::Definition&, DWORD, const std::atomic_bool&) {
                                ++shown;
                                return true;
                              }) &&
            shown == 1,
        "session adapter cannot execute process/power");
  sv::OwnerExchange disconnected = [&](const ct::Request& packet, ct::Response* response) {
    response->status = Status::ok;
    if (packet.command == Command::get) {
      response->body = {{"cancelled", Value(true)}};
      return true;
    }
    if (packet.command == Command::update)
      Check(!packet.body.at("success").get<bool>(), "cancelled UI never reports success");
    return true;
  };
  Check(!sv::RunSessionAction(request,
                              disconnected,
                              [&](const dm::Definition&, DWORD, const std::atomic_bool& cancelled) {
                                const auto until = GetTickCount64() + 1000;
                                while (!cancelled.load() && GetTickCount64() < until)
                                  std::this_thread::sleep_for(std::chrono::milliseconds(1));
                                SetLastError(ERROR_CANCELLED);
                                return false;
                              }),
        "modal/session cancellation is bounded and acknowledged as failure");
  std::cout << "host owner process/session adapters passed with external effects mocked\n";
}

void TestLifecycle() {
  for (int fault = 0; fault < 5; ++fault) {
    std::mutex mutex;
    std::vector<sv::HostStatus> statuses;
    size_t ticks = 0, rejects = 0, stops = 0;
    sv::ServiceLoop loop([&](const sv::HostStatus& status) {
      std::lock_guard<std::mutex> lock(mutex);
      statuses.push_back(status);
    });
    sv::HostActions actions;
    actions.start = [&] {
      if (fault == 1) {
        SetLastError(ERROR_ACCESS_DENIED);
        return false;
      }
      if (fault == 2)
        throw std::runtime_error("startup fault");
      return true;
    };
    actions.tick = [&] {
      ++ticks;
      loop.RequestStop();
      return true;
    };
    actions.reject = [&] {
      ++rejects;
      if (fault == 4)
        throw std::runtime_error("reject fault");
    };
    actions.stop = [&] {
      ++stops;
      return fault != 3;
    };
    const DWORD result = loop.Run(actions);
    Check(result == static_cast<DWORD>(fault == 0   ? ERROR_SUCCESS
                                       : fault == 1 ? ERROR_ACCESS_DENIED
                                       : fault == 2 ? ERROR_UNHANDLED_EXCEPTION
                                       : fault == 3 ? ERROR_WRITE_FAULT
                                                    : ERROR_UNHANDLED_EXCEPTION),
          "SCM result preserves startup/drain failures");
    Check(rejects == 1 && stops == 1 && (fault == 0 || fault == 3 || fault == 4 ? ticks == 1 : ticks == 0),
          "stop rejects admission and drains exactly once");
    Check(statuses.front().state == sv::ServiceState::start_pending && statuses.front().checkpoint == 1 &&
              statuses.back().state == (fault == 3 ? sv::ServiceState::stop_pending : sv::ServiceState::stopped) &&
              statuses.back().error == result && loop.CleanStop() == (fault != 3),
          "SCM status sequence and final error");
    for (const auto& status : statuses)
      if (status.state == sv::ServiceState::start_pending || status.state == sv::ServiceState::stop_pending)
        Check(status.checkpoint && status.wait_hint, "pending status includes progress and wait hint");
  }
  std::mutex mutex;
  std::vector<sv::HostStatus> statuses;
  std::atomic_bool entered{false}, release{false};
  sv::ServiceLoop loop([&](const sv::HostStatus& status) {
    std::lock_guard<std::mutex> lock(mutex);
    statuses.push_back(status);
  });
  auto task = std::async(std::launch::async, [&] {
    sv::HostActions actions;
    actions.start = [&] {
      entered.store(true);
      const auto until = GetTickCount64() + 3000;
      while (!release.load() && GetTickCount64() < until)
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
      return true;
    };
    actions.tick = [&] {
      return false;
    };
    actions.reject = [] {};
    actions.stop = [] {
      return true;
    };
    return loop.Run(actions);
  });
  const auto until = GetTickCount64() + 2000;
  while (!entered.load() && GetTickCount64() < until)
    std::this_thread::sleep_for(std::chrono::milliseconds(1));
  Check(entered.load(), "startup pending fixture");
  loop.RequestStop();
  std::this_thread::sleep_for(std::chrono::milliseconds(1100));
  release.store(true);
  Check(task.wait_for(std::chrono::seconds(3)) == std::future_status::ready && task.get() == ERROR_SUCCESS,
        "stop during startup is responsive and never admits work");
  bool checkpoint = false, stopping = false;
  DWORD last_checkpoint = 0;
  for (const auto& status : statuses) {
    if (status.state == sv::ServiceState::stop_pending) {
      Check(status.checkpoint >= last_checkpoint, "pending checkpoints never reset while startup transitions into shutdown");
      last_checkpoint = status.checkpoint;
      stopping = true;
      checkpoint = checkpoint || status.checkpoint > 1;
    }
    Check(!(stopping && status.state == sv::ServiceState::running), "no running status after stop request");
  }
  Check(checkpoint, "SCM heartbeat advances while startup/drain is waiting");
  std::cout << "host SCM lifecycle pending checkpoints early stop and failures passed\n";
}

sv::PowerGrant Grant(const dm::OwnedSchedule& schedule) {
  return {schedule.identity().owner_sid,
          schedule.identity().schedule_id,
          schedule.action_ids()[0],
          sv::ActionDigest(schedule.definition().children("actions")[0]),
          schedule.identity().revision};
}

int ChildPowerCrash(const std::wstring& root) {
  auto seeded = Disk(root);
  const auto schedule = seeded.schedules.begin()->second.schedule;
  bool armed = false;
  Store store(root, [&](file_ops::Checkpoint checkpoint, const std::wstring&) {
    if (armed && checkpoint == file_ops::Checkpoint::output_published)
      ExitProcess(73);
  });
  Platform platform;
  Clock clock;
  sv::DeviceProvider devices;
  sv::OwnerBroker broker(platform, worker_path, {Grant(schedule)});
  sv::Coordinator coordinator(store, broker, clock, devices);
  Check(coordinator.Start() && coordinator.Pump(), "power crash accepted fixture");
  Peer peer;
  Check(Fetch(broker, peer, platform).status == Status::ok, "power crash authenticated owner");
  broker.SetPowerAdmission([&](const std::string& job, size_t index) {
    return coordinator.AdmitPower(job, index);
  });
  platform.on_power_ = [&] {
    Write(root + L"\\unexpected-effect", "must never execute");
    ExitProcess(99);
  };
  auto body = Binding(platform.tasks_.back()->ticket);
  body["index"] = Value(int64_t{0});
  armed = true;
  Send(broker, peer.value, Command::run, body);
  return 98;
}

void TestPowerCrashAndDeadlines() {
  for (bool peer_exits : {false, true}) {
    Fixture fixture;
    uint64_t now = 100;
    bool armed = false;
    Peer peer;
    Store store(fixture.root_, [&](file_ops::Checkpoint checkpoint, const std::wstring&) {
      if (armed && checkpoint == file_ops::Checkpoint::output_published) {
        if (peer_exits)
          SetEvent(peer.value.process.get());
        else
          now = 1000;
      }
    });
    Platform platform;
    Clock clock;
    sv::DeviceProvider devices;
    const auto schedule = Owned({Definition(dm::Kind::power, {{"operation", Value(int64_t{2})}})});
    sv::OwnerBroker broker(platform, worker_path, {Grant(schedule)}, [&] {
      return now;
    });
    sv::Coordinator coordinator(store, broker, clock, devices);
    Check(coordinator.Start() && coordinator.Put(alice, schedule, 0) == sv::CoordinatorResult::ok &&
              coordinator.Run(alice, schedule.identity().schedule_id) == sv::CoordinatorResult::ok && coordinator.Pump(),
          "power post-commit deadline fixture");
    Check(Fetch(broker, peer, platform).status == Status::ok, "power deadline owner bound");
    broker.SetPowerAdmission([&](const std::string& id, size_t index) {
      return coordinator.AdmitPower(id, index);
    });
    auto body = Binding(platform.tasks_.back()->ticket);
    body["index"] = Value(int64_t{0});
    body["deadline"] = Value(int64_t{500});
    armed = true;
    const auto result = Send(broker, peer.value, Command::run, body);
    Check(result.status == Status::ok && !result.body.at("success").get<bool>() && platform.powers_ == 0 &&
              result.body.at("error").get<int64_t>() == (peer_exits ? ERROR_PROCESS_ABORTED : ERROR_TIMEOUT) &&
              Disk(fixture.root_).jobs.begin()->second.power_intents.size() == 1,
          "expired/disconnected owner after commit cannot invoke broker power");
    armed = false;
    platform.FinishAll();
    Check(coordinator.Stop(), "deadline owner terminated");
  }
  Fixture fixture;
  const auto schedule = Owned({Definition(dm::Kind::power, {{"operation", Value(int64_t{2})}})});
  {
    Store seed(fixture.root_);
    sv::CoordinatorState state;
    Check(seed.Open(&state), "power crash store seed");
    state.schedules.emplace(schedule.identity().schedule_id, sv::ScheduleState{schedule, {}});
    state.pending.push_back({schedule.identity().schedule_id, 1, -1, 30000000, {}});
    Check(seed.Commit(state).success, "power crash pending snapshot durable");
  }
  wchar_t executable[MAX_PATH] = {};
  Check(GetModuleFileNameW(nullptr, executable, MAX_PATH), "power crash test image");
  std::wstring command = L"\"" + std::wstring(executable) + L"\" --power-crash \"" + fixture.root_ + L"\"";
  STARTUPINFOW startup = {};
  startup.cb = sizeof(startup);
  PROCESS_INFORMATION process = {};
  Check(CreateProcessW(executable, command.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, nullptr, &startup, &process),
        "owned power-intent crash child");
  CloseHandle(process.hThread);
  const DWORD wait = WaitForSingleObject(process.hProcess, 5000);
  if (wait != WAIT_OBJECT_0) {
    TerminateProcess(process.hProcess, 97);
    WaitForSingleObject(process.hProcess, 5000);
  }
  DWORD code = 0;
  GetExitCodeProcess(process.hProcess, &code);
  CloseHandle(process.hProcess);
  Check(wait == WAIT_OBJECT_0 && code == 73 &&
            GetFileAttributesW((fixture.root_ + L"\\unexpected-effect").c_str()) == INVALID_FILE_ATTRIBUTES,
        "child dies after durable power intent and before mocked backend");
  {
    Store store(fixture.root_);
    Platform platform;
    Clock clock;
    sv::DeviceProvider devices;
    sv::OwnerBroker broker(platform, worker_path, {Grant(schedule)});
    sv::Coordinator coordinator(store, broker, clock, devices);
    Check(coordinator.Start() && coordinator.Jobs(alice).size() == 1 && coordinator.Jobs(alice)[0].status == sv::JobStatus::interrupted &&
              coordinator.Jobs(alice)[0].power_intents == std::vector<std::string>{schedule.action_ids()[0]} && platform.recoveries_ == 1 &&
              platform.launches_ == 0 && platform.powers_ == 0,
          "recovery retains spent power intent and never replays uncertain action");
    Check(!coordinator.AdmitPower(coordinator.Jobs(alice)[0].job_id, 0) && coordinator.Stop(),
          "interrupted action cannot regain power admission");
    auto state = Disk(fixture.root_);
    std::string bytes;
    Check(sv::SaveState(state, &bytes), "old codec fixture");
    Value encoded;
    Check(ct::ParseJson(bytes, &encoded), "old codec JSON");
    for (int version : {1, 2}) {
      auto old = encoded.get<Object>();
      old["schema_version"] = Value(static_cast<int64_t>(version));
      for (auto& item : old.at("jobs").get<Array>())
        item.get<Object>().erase("power_intents");
      if (version == 1)
        old.erase("ipc");
      sv::CoordinatorState loaded;
      Check(sv::LoadState(Value(old).serialize(), &loaded) && loaded.jobs.size() == 1 && loaded.jobs.begin()->second.power_intents.empty(),
            "version one/two jobs remain readable without invented power intents");
    }
  }
  std::cout << "host power commit deadlines peer exit crash and legacy job formats passed\n";
}

void TestPinnedTransport() {
  Fixture fixture;
  ct::CallerIdentity caller;
  HANDLE token = nullptr;
  DWORD error = 0;
  Check(OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &token), "pin fixture token");
  Check(sv::ReadTokenIdentity(token, &caller, &error), "pin fixture identity");
  CloseHandle(token);
  sv::PipeOptions options;
  options.name = L"\\\\.\\pipe\\BackUpTimeHostTest-" + sv::Wide(sv::NewId());
  options.broker_sid = caller.sid;
  options.client_sid = caller.sid == bob.sid ? alice.sid : bob.sid;
  options.pin_peers = true;
  sv::PipeServer server;
  Check(server.Start(options, &error), "pinned peer server");
  sv::PipeClient client({L"", GetCurrentProcess()});
  ct::Response response;
  ct::Request request{sv::NewId(), Command::hello, {}};
  auto task = std::async(std::launch::async, [&] {
    return client.Call(options.name, request, &response, 1000, nullptr, &error);
  });
  bool pinned = false;
  const auto until = GetTickCount64() + 3000;
  while (task.wait_for(std::chrono::milliseconds(1)) != std::future_status::ready && GetTickCount64() < until) {
    server.Poll([&](const sv::PipePeer& peer, const std::string& bytes) {
      ct::Request packet;
      Check(ct::ParseRequest(bytes, &packet) == Status::ok, "pinned message parsed");
      pinned = peer.process && peer.process_id == GetCurrentProcessId() && GetProcessId(peer.process.get()) == peer.process_id &&
               peer.caller.sid == caller.sid && WaitForSingleObject(peer.process.get(), 0) == WAIT_TIMEOUT;
      return ct::Response{packet.request_id, Status::ok, {}};
    });
  }
  const bool ready = task.wait_for(std::chrono::milliseconds(0)) == std::future_status::ready;
  if (!ready)
    server.Stop();
  Check(ready && task.get() && pinned, "native transport supplies pinned process identity rather than wire PID");
  server.Stop();
  std::cout << "host native pinned peer transport passed\n";
}

DWORD GateProbe(const std::wstring& root) {
  wchar_t executable[32768] = {};
  Check(GetModuleFileNameW(nullptr, executable, static_cast<DWORD>(std::size(executable))) != 0, "gate child executable");
  std::wstring command = L"\"" + std::wstring(executable) + L"\" --gate-probe \"" + root + L"\"";
  STARTUPINFOW startup = {};
  startup.cb = sizeof(startup);
  PROCESS_INFORMATION process = {};
  Check(CreateProcessW(executable, command.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, nullptr, &startup, &process),
        "disposable gate child launch");
  CloseHandle(process.hThread);
  const auto waited = WaitForSingleObject(process.hProcess, 5000);
  if (waited != WAIT_OBJECT_0) {
    TerminateProcess(process.hProcess, ERROR_TIMEOUT);
    WaitForSingleObject(process.hProcess, 5000);
    CloseHandle(process.hProcess);
    throw std::runtime_error("disposable gate child timeout");
  }
  DWORD result = 0;
  const bool read = GetExitCodeProcess(process.hProcess, &result) != FALSE;
  CloseHandle(process.hProcess);
  Check(read, "gate child exit status");
  return result;
}

void TestMigrationFiles() {
  Fixture fixture;
  const auto first = fixture.root_ + L"\\first.json", second = fixture.root_ + L"\\second.json";
  const std::string original = " {\n\"schedules\":[{\"type\":3,\"alias\":\"first\",\"active\":true,\"actions\":[],\"events\":[]}]} \n";
  const std::string other = "{\"schedules\":[{\"type\":3,\"alias\":\"second\",\"actions\":[],\"events\":[]}]}";
  Write(first, original);
  Write(second, other);
  Write(fixture.root_ + L"\\backup-payload.bin", "retain backup bytes");
  const auto flags = GetFileAttributesW(first.c_str());
  Check(sv::ReadMigrationFile(first) == original, "migration reads exact source bytes");
  const auto directory = sv::PrivateMigrationDirectory(fixture.root_);
  sv::WriteMigrationFile(directory + L"\\snapshot.json", original);
  Check(sv::ReadMigrationFile(directory + L"\\snapshot.json") == original, "flushed immutable migration snapshot");
  {
    ItemRoot pins;
    sv::PinMigrationDirectory(directory, &pins);
    Check(!MoveFileW(directory.c_str(), (directory + L"-moved").c_str()), "bundle directory stays pinned through publication");
  }
  const auto current = sv::MigrationCaller();
  const auto public_sddl = "D:P(A;OICI;FA;;;SY)(A;OICI;FA;;;BA)(A;OICI;FA;;;" + current.sid + ")(A;OICI;GR;;;WD)";
  PSECURITY_DESCRIPTOR descriptor = nullptr;
  Check(ConvertStringSecurityDescriptorToSecurityDescriptorA(public_sddl.c_str(), SDDL_REVISION_1, &descriptor, nullptr) &&
            SetFileSecurityW(directory.c_str(), DACL_SECURITY_INFORMATION | PROTECTED_DACL_SECURITY_INFORMATION, descriptor),
        "disposable public-reader ACL fixture");
  LocalFree(descriptor);
  bool public_rejected = false;
  try {
    sv::WriteMigrationFile(directory + L"\\private-only.json", "private configuration");
  } catch (const std::exception&) {
    public_rejected = true;
  }
  Check(public_rejected && GetFileAttributesW((directory + L"\\private-only.json").c_str()) == INVALID_FILE_ATTRIBUTES,
        "world-readable snapshot parent is rejected before configuration writes");
  const auto private_sddl = "D:P(A;OICI;FA;;;SY)(A;OICI;FA;;;BA)(A;OICI;FA;;;" + current.sid + ")";
  descriptor = nullptr;
  Check(ConvertStringSecurityDescriptorToSecurityDescriptorA(private_sddl.c_str(), SDDL_REVISION_1, &descriptor, nullptr) &&
            SetFileSecurityW(directory.c_str(), DACL_SECURITY_INFORMATION | PROTECTED_DACL_SECURITY_INFORMATION, descriptor),
        "restore disposable private-reader ACL fixture");
  LocalFree(descriptor);
  bool rejected = false;
  {
    // Workspace ancestors permit Authenticated Users to write. Trust that group
    // only for this namespace/sharing fixture, never in production policy.
    const std::set<std::string> trusted{
        "S-1-5-18", "S-1-5-32-544", "S-1-5-11", current.sid, "S-1-5-80-956008885-3418522649-1831038044-1853292631-2271478464"};
    sv::ProtectedPaths pins;
    Check(pins.Pin(directory, true, trusted), "native host accepts private current-token directory fixture");
    Check(!MoveFileW(directory.c_str(), (directory + L"-moved").c_str()), "host directory pins participate in delete sharing");
    sv::CoordinatorStore store(directory);
    sv::CoordinatorState state;
    Check(store.Open(&state), "host directory pins permit coordinator child creation");
    state.sequence = 1;
    Check(store.Commit(state).success, "host no-delete pins permit guarded child publication");
    sv::HostConfig config;
    config.root = directory;
    config.service_sid = current.sid;
    Check(!sv::VerifyDeployment(config, nullptr) && GetLastError() == ERROR_INVALID_PARAMETER,
          "invalid marker pin argument keeps diagnostic");
    sv::ProtectedPaths missing;
    const bool accepted = sv::VerifyDeployment(config, &missing);
    const DWORD error = GetLastError();
    Check(!accepted && (error == ERROR_FILE_NOT_FOUND || error == ERROR_PATH_NOT_FOUND || error == ERROR_ACCESS_DENIED) &&
              file_ops::GetFailureDiagnostic().error == error,
          "missing/untrusted deployment path retains native failure diagnostic through handle cleanup");
  }
  try {
    sv::WriteMigrationFile(directory + L"\\snapshot.json", "replace");
  } catch (const std::exception&) {
    rejected = true;
  }
  Check(rejected && Read(directory + L"\\snapshot.json") == original, "snapshot cannot overwrite an existing name");
  rejected = false;
  try {
    sv::ReadMigrationFile(first, 8);
  } catch (const std::exception&) {
    rejected = true;
  }
  Check(rejected && Read(first) == original, "bounded migration read preserves source");
  auto owner = sv::ExecutionOwner::Acquire(fixture.root_);
  Check(owner && !sv::ExecutionOwner::Acquire(fixture.root_), "one execution owner per control root");
  Check(GateProbe(fixture.root_) == ERROR_SHARING_VIOLATION, "execution owner excludes a separate process");
  owner.reset();
  Check(sv::ExecutionOwner::Acquire(fixture.root_) != nullptr, "execution ownership releases with handle lifetime");
  Check(GateProbe(fixture.root_) == ERROR_SUCCESS, "separate process acquires only after owner releases");
  const auto linked = fixture.root_ + L"\\linked.json";
  Check(CreateHardLinkW(linked.c_str(), first.c_str(), nullptr) != FALSE, "migration hard-link fixture");
  rejected = false;
  try {
    sv::ReadMigrationFile(linked);
  } catch (const std::exception&) {
    rejected = true;
  }
  Check(rejected && Read(first) == original && DeleteFileW(linked.c_str()), "migration rejects linked input without touching bytes");
  Check(DeleteFileW((fixture.root_ + L"\\execution-owner.lock").c_str()) &&
            CreateHardLinkW((fixture.root_ + L"\\execution-owner.lock").c_str(), first.c_str(), nullptr),
        "linked execution gate fixture");
  Check(!sv::ExecutionOwner::Acquire(fixture.root_) && Read(first) == original, "linked gate cannot redirect control writes");
  Check(DeleteFileW((fixture.root_ + L"\\execution-owner.lock").c_str()), "linked gate fixture cleanup");

  // Actual Windows files/current-token snapshots, trusted synthetic DTO actors;
  // this does not enroll accounts or qualify administrator/service ACL behavior.
  const ct::CallerIdentity actor{sv::MigrationCaller().sid, true};
  const std::vector<sv::MigrationSource> sources{{first, alice.sid, true}, {second, bob.sid, true}};
  const auto deployment = sv::NewId();
  const auto failed =
      sv::StageLegacySources(fixture.root_, sources, actor, deployment, [&](file_ops::Checkpoint point, const std::wstring&) {
        if (point == file_ops::Checkpoint::temporary_copied)
          throw std::runtime_error("injected migration precommit failure");
      });
  const auto bundle = fixture.root_ + L"\\migration\\" + sv::Wide(deployment);
  Check(!failed.success && !failed.committed && Read(bundle + L"\\source-0.json") == original &&
            Read(bundle + L"\\source-1.json") == other &&
            GetFileAttributesW((fixture.root_ + L"\\state\\coordinator.json").c_str()) == INVALID_FILE_ATTRIBUTES,
        "precommit failure retains both source snapshots without a partial store");
  const auto result = sv::StageLegacySources(fixture.root_, sources, actor, deployment);
  sv::CoordinatorState state;
  const auto state_path = fixture.root_ + L"\\state\\coordinator.json";
  const auto state_bytes = Read(state_path);
  Check(
      result.success && result.committed && sv::LoadState(state_bytes, &state) && state.schedules.size() == 2 && state.receipts.size() == 2,
      "offline migration atomically publishes two owner collections and receipts");
  std::set<std::string> owners;
  for (const auto& schedule : state.schedules) {
    owners.insert(schedule.second.schedule.identity().owner_sid);
    Check(!schedule.second.schedule.definition().fields().at("active").get<bool>(), "offline imports start disabled");
  }
  Check(owners == std::set<std::string>{alice.sid, bob.sid} && sv::StageLegacySources(fixture.root_, sources, actor, deployment).success &&
            Read(state_path) == state_bytes && Read(first) == original && Read(second) == other &&
            GetFileAttributesW(first.c_str()) == flags && Read(fixture.root_ + L"\\backup-payload.bin") == "retain backup bytes",
        "explicit offline replay preserves IDs, source attributes and backup payloads");
  auto wrong = sources;
  wrong[1].owner_sid = "S-1-5-21-1003";
  rejected = false;
  try {
    sv::StageLegacySources(fixture.root_, wrong, actor, deployment);
  } catch (const std::exception&) {
    rejected = true;
  }
  Check(rejected && Read(state_path) == state_bytes, "offline replay cannot change selected owner");
  wrong[1].owner_sid = alice.sid;
  rejected = false;
  try {
    sv::StageLegacySources(fixture.root_, wrong, actor, sv::NewId());
  } catch (const std::exception&) {
    rejected = true;
  }
  Check(rejected && Read(state_path) == state_bytes, "duplicate owner collections are refused without an ambiguous merge");
  {
    sv::CoordinatorStore live(fixture.root_);
    sv::CoordinatorState loaded;
    Check(live.Open(&loaded) && !sv::StageLegacySources(fixture.root_, sources, actor, sv::NewId()).success &&
              Read(state_path) == state_bytes,
          "active coordinator store prevents offline mutation");
  }
  Fixture uncertain;
  const std::vector<sv::MigrationSource> one{{first, alice.sid, true}};
  const auto ticket = sv::NewId();
  const auto committed = sv::StageLegacySources(uncertain.root_, one, actor, ticket, [](file_ops::Checkpoint point, const std::wstring&) {
    if (point == file_ops::Checkpoint::output_published)
      throw std::runtime_error("injected lost migration publication reply");
  });
  Check(!committed.success && committed.committed && sv::StageLegacySources(uncertain.root_, one, actor, ticket).success,
        "published migration keeps committed ownership and reconciles exact offline replay");
  for (bool accepted : {false, true}) {
    Fixture busy;
    {
      sv::CoordinatorStore store(busy.root_);
      sv::CoordinatorState busy_state;
      Check(store.Open(&busy_state), "busy migration fixture store");
      const auto job = Job({Definition(dm::Kind::pause)});
      if (accepted)
        busy_state.jobs.emplace(job.job_id, job);
      else {
        busy_state.schedules.emplace(job.snapshot.identity().schedule_id, sv::ScheduleState{job.snapshot, {}});
        busy_state.pending.push_back(job.trigger);
      }
      busy_state.sequence = 1;
      Check(store.Commit(busy_state).success, "durable queued/accepted migration fixture");
    }
    const auto before = Read(busy.root_ + L"\\state\\coordinator.json");
    Check(!sv::StageLegacySources(busy.root_, one, actor, sv::NewId()).success && Read(busy.root_ + L"\\state\\coordinator.json") == before,
          "offline migration refuses queued or uncertain accepted work without replay or metadata loss");
  }
  std::cout << "migration immutable snapshots native gate multi-owner atomic staging faults and replay passed\n";
}
}  // namespace

int wmain(int argc, wchar_t** argv) {
  std::cout << std::unitbuf;
  try {
    if (argc == 3 && std::wstring(argv[1]) == L"--gate-probe") {
      auto gate = sv::ExecutionOwner::Acquire(argv[2]);
      return gate ? ERROR_SUCCESS : static_cast<int>(GetLastError());
    }
    if (argc == 3 && std::wstring(argv[1]) == L"--power-crash")
      return ChildPowerCrash(argv[2]);
    const Object active{{"schema_version", Value(int64_t{1})},
                        {"protocol_version", Value(ct::kProtocolVersion)},
                        {"deployment_id", Value(sv::NewId())},
                        {"status", Value(std::string("active"))},
                        {"build", Value(ct::BuildIdentity())},
                        {"package_sha256", Value(std::string(64, 'a'))}};
    Check(sv::ActiveDeployment(Value(active).serialize()), "compatible committed deployment admitted");
    for (const auto& field : active) {
      auto invalid = active;
      invalid.erase(field.first);
      Check(!sv::ActiveDeployment(Value(invalid).serialize()), "incomplete deployment marker refused");
    }
    for (const auto& field : {"schema_version", "protocol_version", "deployment_id", "build", "package_sha256"}) {
      auto invalid = active;
      invalid[field] = Value(std::string("invalid"));
      Check(!sv::ActiveDeployment(Value(invalid).serialize()), "invalid deployment compatibility refused");
    }
    for (const auto& status : {"pending", "rolled_back", "removed", ""}) {
      auto invalid = active;
      invalid["status"] = Value(std::string(status));
      Check(!sv::ActiveDeployment(Value(invalid).serialize()), "incomplete/removed deployment never admits scheduler");
    }
    Check(!sv::ActiveDeployment(Value(active).serialize() + "{}") && !sv::ActiveDeployment("{}"), "strict deployment JSON");
    TestPolicies();
    TestWorkerProtocol();
    TestSessions();
    TestPowerAndRecovery();
    TestOwnerEngine();
    TestCoordinatedOwnerStop();
    TestReadinessViews();
    TestSessionAndProcessAdapters();
    TestLifecycle();
    TestPowerCrashAndDeadlines();
    TestPinnedTransport();
    TestMigrationFiles();
    std::cout << "service host passed " << checks
              << " checks across 12 groups; current-token fixtures/mock tasks, VM qualification pending\n";
    return 0;
  } catch (const std::exception& error) {
    std::cerr << "service host regression: " << error.what() << " (win32 " << GetLastError() << ")\n";
    return 1;
  }
}
