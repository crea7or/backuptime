#include "stdafx.h"

#include <objbase.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <set>
#include <stdexcept>
#include <thread>

#include "../../service/coordinator.h"
#include "../../service/file_lease.h"

namespace {
namespace contracts = backup::contracts;
namespace domain = backup::domain;
namespace engine = backup::engine;
using backup::service::Clock;
using backup::service::Coordinator;
using backup::service::CoordinatorResult;
using backup::service::CoordinatorState;
using backup::service::CoordinatorStore;
using backup::service::CrossProcessFileLease;
using backup::service::DeviceMatches;
using backup::service::DeviceProvider;
using backup::service::DeviceSignal;
using backup::service::JobRecord;
using backup::service::JobStatus;
using backup::service::kMaximumJobs;
using backup::service::kMaximumPending;
using backup::service::LoadState;
using backup::service::MakeEngineWorker;
using backup::service::NewId;
using backup::service::SaveState;
using backup::service::ScheduleState;
using backup::service::TimeMatches;
using backup::service::Utf8;
using backup::service::Wide;
using backup::service::Worker;
using backup::service::WorkerHost;
using domain::Definition;
using domain::Kind;
using Object = picojson::object;
using Array = picojson::array;
using Value = picojson::value;
using Result = CoordinatorResult;
std::atomic<size_t> checks{0};
const contracts::CallerIdentity alice{"S-1-5-21-1001"}, bob{"S-1-5-21-1002"}, admin{"S-1-5-21-1003", true};

void Check(bool value, const char* message) {
  ++checks;
  if (!value)
    throw std::runtime_error(message);
}

class Event {
 public:

  Event() : name_(L"Local\\BackUpTimeCoordinatorTest-" + Wide(NewId())), handle_(CreateEventW(nullptr, TRUE, FALSE, name_.c_str())) {
    Check(handle_ && GetLastError() != ERROR_ALREADY_EXISTS, "exclusive event");
  }

  ~Event() {
    CloseHandle(handle_);
  }

  void Set() {
    Check(SetEvent(handle_) != FALSE, "signal event");
  }

  bool Wait(DWORD timeout = 5000) const {
    return WaitForSingleObject(handle_, timeout) == WAIT_OBJECT_0;
  }

  std::wstring name_;
  HANDLE handle_;
};

class Fixture {
 public:

  Fixture() {
    wchar_t full[MAX_PATH] = {};
    const auto relative = L"..\\..\\tests\\coordinator-" + Wide(NewId());
    Check(GetFullPathNameW(relative.c_str(), MAX_PATH, full, nullptr) > 0, "fixture absolute path");
    path_ = full;
    Check(CreateDirectoryW(path_.c_str(), nullptr) != FALSE, "exclusive disposable directory");
  }

  ~Fixture() {
    std::error_code error;
    std::filesystem::remove_all(path_, error);
  }

  std::wstring path_;
};

void Write(const std::wstring& path, const std::string& bytes) {
  std::ofstream file(path, std::ios::binary | std::ios::trunc);
  file.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
  file.close();
  Check(!file.fail(), "fixture write");
}

std::string Read(const std::wstring& path) {
  std::ifstream file(path, std::ios::binary);
  Check(file.good(), "fixture read");
  return {std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
}

CoordinatorState Disk(const std::wstring& path) {
  CoordinatorState state;
  Check(LoadState(Read(path + L"\\state\\coordinator.json"), &state), "durable state readable");
  return state;
}

Definition Model(Object object) {
  Definition model;
  Check(Definition::Load(object, &model), "test model load");
  return model;
}

Definition Time(int64_t minute, int period = 0, int64_t value = 0, int days = 0) {
  return Model({{"type", Value(int64_t{1})},
                {"event_activation_time", Value(minute)},
                {"periodicity_selected", Value(int64_t(period))},
                {"periodicity_value", Value(value)},
                {"week_days_filter", Value(int64_t(days))}});
}

Definition Action(Kind kind = Kind::pause) {
  Object fields{{"type", Value(static_cast<int64_t>(kind))}};
  if (kind == Kind::remove)
    fields["source_folders"] = Value(Array{});
  return Model(fields);
}

domain::OwnedSchedule Owned(const contracts::CallerIdentity& owner,
                            const std::vector<Definition>& events = {},
                            bool one_shot = false,
                            const std::vector<Definition>& actions = {Action()}) {
  Array event_json, action_json;
  std::vector<std::string> ids;
  for (const auto& event : events)
    event_json.emplace_back(event.Save());
  for (const auto& action : actions) {
    action_json.emplace_back(action.Save());
    ids.push_back(NewId());
  }
  auto definition = Model({{"type", Value(int64_t{3})},
                           {"active", Value(true)},
                           {"alias", Value(std::string("original"))},
                           {"delete_after_event", Value(one_shot)},
                           {"actions", Value(action_json)},
                           {"events", Value(event_json)}});
  domain::OwnedSchedule owned;
  Check(domain::OwnedSchedule::ImportLegacy(definition, owner, NewId(), ids, "", false, &owned) == contracts::Result::ok, "owned import");
  auto json = owned.Save();
  json.at("definition").get<Object>()["active"] = Value(true);
  Check(domain::OwnedSchedule::Load(json, &owned), "explicit test enrollment activation");
  return owned;
}

domain::OwnedSchedule Edit(const domain::OwnedSchedule& schedule, const std::function<void(Object&)>& edit) {
  auto json = schedule.Save();
  edit(json.at("definition").get<Object>());
  domain::OwnedSchedule result;
  Check(domain::OwnedSchedule::Load(json, &result), "edited draft");
  return result;
}

class TestClock : public Clock {
 public:

  int64_t Minute() override {
    return minute_;
  }

  int64_t minute_ = 30000000;
};

struct Control {
  bool started = false, done = false, cancelled = false, finish_on_cancel = true, start_ok = true;
  size_t joins = 0;
  JobRecord record;
  engine::JobResult result;
  std::function<void()> on_start;

  void Success() {
    result = {};
    result.success = true;
    for (const auto& action : record.snapshot.definition().children("actions")) {
      (void)action;
      result.actions.push_back({true});
    }
    done = true;
  }
};

class TestWorker : public Worker {
 public:

  explicit TestWorker(std::shared_ptr<Control> control) : control_(std::move(control)) {
  }

  bool Start() override {
    control_->started = true;
    if (control_->on_start)
      control_->on_start();
    return control_->start_ok;
  }

  bool Finished() const override {
    return control_->done;
  }

  void Cancel() override {
    control_->cancelled = true;
    if (control_->finish_on_cancel) {
      control_->done = true;
      control_->result = {};
      control_->result.cancelled = true;
      control_->result.error = ERROR_CANCELLED;
    }
  }

  engine::JobResult Join() override {
    Check(control_->done || !control_->started, "coordinator joins only terminated or never-started workers");
    ++control_->joins;
    return control_->result;
  }

 private:

  std::shared_ptr<Control> control_;
};

class Host : public WorkerHost {
 public:

  bool Ready(const std::string& sid) override {
    return blocked_.count(sid) == 0;
  }

  std::unique_ptr<Worker> Prepare(const JobRecord& job, const std::wstring& path) override {
    Check(!path.empty(), "explicit shared lease path");
    if (reject_)
      return {};
    auto control = std::make_shared<Control>();
    control->record = job;
    control->start_ok = start_ok_;
    control->on_start = on_start_;
    controls_.push_back(control);
    return std::make_unique<TestWorker>(control);
  }

  std::set<std::string> blocked_;
  std::vector<std::shared_ptr<Control>> controls_;
  std::function<void()> on_start_;
  bool reject_ = false, start_ok_ = true;

  std::unique_ptr<Worker> Recover(const JobRecord& job, const std::wstring& path) override {
    if (recover_)
      return recover_(job, path);
    return {};  // This test host has no processes surviving its own destruction.
  }

  std::function<std::unique_ptr<Worker>(const JobRecord&, const std::wstring&)> recover_;
};

class Store : public CoordinatorStore {
 public:

  explicit Store(const std::wstring& path, file_ops::Observer observer = {}) : CoordinatorStore(path, std::move(observer)) {
  }

  int failure_ = 0;
  size_t writes_ = 0;

 protected:

  BOOL Write(HANDLE file, const void* bytes, DWORD size, DWORD* written) override {
    ++writes_;
    if (failure_ == 1) {
      SetLastError(ERROR_DISK_FULL);
      return FALSE;
    }
    if (failure_ == 4)
      size = std::min<DWORD>(size, 7);
    if (failure_ == 5) {
      *written = 0;
      return TRUE;
    }
    return CoordinatorStore::Write(file, bytes, size, written);
  }

  BOOL Flush(HANDLE file) override {
    if (failure_ == 2) {
      SetLastError(ERROR_WRITE_FAULT);
      return FALSE;
    }
    return CoordinatorStore::Flush(file);
  }

  BOOL Close(HANDLE file) noexcept override {
    const BOOL closed = CoordinatorStore::Close(file);
    if (failure_ == 3) {
      SetLastError(ERROR_WRITE_FAULT);
      return FALSE;
    }
    return closed;
  }
};

int64_t Minute(WORD year, WORD month, WORD day, WORD hour = 0, WORD minute = 0) {
  SYSTEMTIME time = {};
  time.wYear = year;
  time.wMonth = month;
  time.wDay = day;
  time.wHour = hour;
  time.wMinute = minute;
  FILETIME value;
  Check(SystemTimeToFileTime(&time, &value) != FALSE, "fixed calendar conversion");
  return static_cast<int64_t>((((uint64_t(value.dwHighDateTime) << 32) | value.dwLowDateTime) - 116444736000000000) / 600000000);
}

void TestEvents() {
  const auto origin = Minute(2024, 2, 29, 12, 34);
  Check(!TimeMatches(Time(origin), origin - 1) && TimeMatches(Time(origin), origin) && !TimeMatches(Time(origin), origin + 1),
        "one-time minute boundary");
  for (int period = 3; period <= 5; ++period) {
    const int64_t step = 7 * (period == 3 ? 1440 : (period == 4 ? 60 : 1));
    const auto event = Time(origin, period, 7);
    Check(TimeMatches(event, origin) && TimeMatches(event, origin + step) && !TimeMatches(event, origin + step - 1),
          "periodic minute arithmetic");
  }
  Check(TimeMatches(Time(origin, 1, 1), Minute(2028, 2, 29, 12, 34)) && !TimeMatches(Time(origin, 1, 1), Minute(2025, 3, 1, 12, 34)),
        "leap-year matching without date rollover");
  const auto january = Minute(2024, 1, 31, 9);
  Check(!TimeMatches(Time(january, 2, 1), Minute(2024, 2, 29, 9)) && TimeMatches(Time(january, 2, 1), Minute(2024, 3, 31, 9)),
        "monthly 31st skips short months");
  Check(TimeMatches(Time(origin, 0, 0, 1 << 4), origin) && !TimeMatches(Time(origin, 0, 0, 1 << 3), origin),
        "independent Thursday weekday bit");
  Check(!TimeMatches(Time(origin), -1) && !TimeMatches(Time(origin), 538572960) && !TimeMatches(Action(), origin),
        "invalid clock and passive non-time events");
  size_t reads = 0;
  DeviceProvider provider([&](const std::wstring&, std::wstring* name) {
    ++reads;
    *name = L"Archive Drive";
    return true;
  });
  Check(!provider.Post(true, 0) && !provider.Post(true, DWORD{1} << 26), "invalid device masks");
  std::thread callback([&] {
    Check(provider.Post(true, (DWORD{1} << 3) | (DWORD{1} << 25)), "callback enqueue");
  });
  callback.join();
  Check(reads == 0, "notification callback does not read the filesystem");
  std::vector<DeviceSignal> signals;
  Check(provider.Peek(&signals) && signals.size() == 2 && signals[0].path == L"D:\\" && signals[1].path == L"Z:\\", "multi-volume signals");
  Check(provider.Peek(&signals) && reads == 2, "unacknowledged device event retains label snapshot");
  auto device =
      Model({{"type", Value(int64_t{26})}, {"device_state", Value(int64_t{3})}, {"device_name_mask", Value(std::string("archive*"))}});
  Check(DeviceMatches(device, signals[0]), "device mask case and arrival");
  provider.Acknowledge();
  Check(provider.Post(false, DWORD{1} << 3) && provider.Peek(&signals) && !signals[0].arrival && signals[0].label == L"Archive Drive" &&
            reads == 2,
        "removal uses cached label without reading departed volume");
  provider.Acknowledge();
  Check(!provider.Peek(&signals), "device queue drained");
  for (size_t i = 0; i < 256; ++i)
    Check(provider.Post(true, 1), "bounded queue admission");
  Check(!provider.Post(true, 1), "full queue reports rejection to transport");
  bool throw_reader = true;
  DeviceProvider exceptional([&](const std::wstring& path, std::wstring* label) {
    if (throw_reader && path == L"Z:\\")
      throw std::runtime_error("label reader");
    *label = path;
    return true;
  });
  Check(exceptional.Post(true, (DWORD{1} << 3) | (DWORD{1} << 25)), "exceptional multi-volume fixture");
  bool threw = false;
  try {
    exceptional.Peek(&signals);
  } catch (const std::runtime_error&) {
    threw = true;
  }
  throw_reader = false;
  Check(threw && exceptional.Peek(&signals) && signals.size() == 2 && signals[0].path == L"D:\\" && signals[1].path == L"Z:\\",
        "label-reader exception preserves the complete unacknowledged notification");
  exceptional.Acknowledge();
  Check(exceptional.Post(false, (DWORD{1} << 3) | (DWORD{1} << 25)) && exceptional.Peek(&signals) && signals.size() == 2 &&
            signals[0].label == L"D:\\" && signals[1].label == L"Z:\\",
        "retried notification publishes the complete removal label cache");
  std::cout << "coordinator calendar/device providers passed\n";
}

void TestCodecAndStore() {
  Fixture fixture;
  CoordinatorState state;
  const auto schedule = Owned(alice, {Time(30000000)});
  state.schedules.emplace(schedule.identity().schedule_id, ScheduleState{schedule, {-1}});
  state.sequence = 1;
  std::string json;
  Check(SaveState(state, &json), "state serialization");
  CoordinatorState loaded;
  Check(LoadState(json, &loaded) && loaded.sequence == 1 && loaded.schedules.at(schedule.identity().schedule_id).event_minutes[0] == -1,
        "independent state roundtrip");
  for (const std::string& invalid :
       {std::string("[]"), std::string("null"), std::string("{}"), json + "false", std::string(33, '[') + std::string(33, ']')})
    Check(!LoadState(invalid, &loaded) && loaded.sequence == 1, "malformed load preserves prior state");
  Value value;
  std::string error;
  picojson::parse(value, json.begin(), json.end(), &error);
  value.get<Object>()["pending"] = Value(Array{Value(true)});
  Check(!LoadState(value.serialize(), &loaded), "typed decoder rejects wrong nested type without assertions");
  {
    Store store(fixture.path_);
    CoordinatorState empty;
    Check(store.Open(&empty) && empty.sequence == 0 && store.Commit(state).success, "new durable store");
    Store second(fixture.path_);
    Check(!second.Open(&empty), "exclusive coordinator instance lock");
    const auto before = Read(fixture.path_ + L"\\state\\coordinator.json");
    for (int failure = 1; failure <= 3; ++failure) {
      store.failure_ = failure;
      state.sequence = 2;
      const auto result = store.Commit(state);
      const auto diagnostic = file_ops::GetFailureDiagnostic();
      const DWORD expected_error = failure == 1 ? ERROR_DISK_FULL : ERROR_WRITE_FAULT;
      Check(diagnostic.error == expected_error && diagnostic.stage &&
                std::wstring(diagnostic.stage) ==
                    (failure == 1 ? L"coordinator_write" : (failure == 2 ? L"coordinator_flush" : L"coordinator_close")),
            "storage native stage/error survive checked close and owned cleanup");
      Check(!result.success && !result.committed && Read(fixture.path_ + L"\\state\\coordinator.json") == before,
            "write/flush/close fault preserves complete prior envelope");
    }
    store.failure_ = 5;
    Check(!store.Commit(state).success && Read(fixture.path_ + L"\\state\\coordinator.json") == before,
          "zero-byte successful write fails without publication");
    store.failure_ = 4;
    store.writes_ = 0;
    Check(store.Commit(state).success && store.writes_ > 1 && Disk(fixture.path_).sequence == 2,
          "short writes complete the whole bounded envelope before publication");
  }
  {
    Store reopened(fixture.path_);
    Check(reopened.Open(&loaded) && loaded.sequence == 2, "reopen durable sequence");
  }
  Write(fixture.path_ + L"\\state\\coordinator.json", "corrupt");
  Store corrupt(fixture.path_);
  Check(!corrupt.Open(&loaded) && !corrupt.Commit(state).success && Read(fixture.path_ + L"\\state\\coordinator.json") == "corrupt",
        "corrupt store fails closed without overwriting evidence");
  for (const wchar_t* name : {L"coordinator.lock", L"file-actions.lease", L"state\\coordinator.json"}) {
    Fixture aliases;
    Check(CreateDirectoryW((aliases.path_ + L"\\state").c_str(), nullptr) != FALSE, "alias state directory");
    const auto victim = aliases.path_ + L"\\victim";
    Write(victim, json);
    Check(CreateHardLinkW((aliases.path_ + L"\\" + name).c_str(), victim.c_str(), nullptr) != FALSE, "control/state hardlink fixture");
    Store aliased(aliases.path_);
    Check(!aliased.Open(&loaded) && !aliased.Commit(state).success && Read(victim) == json,
          "linked control/state files fail closed without modifying another name");
  }
  Store relative(L"relative-coordinator-store");
  Check(!relative.Open(&loaded), "store never resolves paths against a host current directory");
  Check(!LoadState(std::string(16 * 1024 * 1024 + 1, ' '), &loaded), "state byte ceiling is enforced before parsing");
  std::cout << "coordinator bounded codec/atomic store passed\n";
}

void TestAdmissionAndOwnership() {
  Fixture fixture;
  Store store(fixture.path_);
  Host host;
  TestClock clock;
  DeviceProvider devices;
  Coordinator coordinator(store, host, clock, devices);
  Check(coordinator.Start(), "coordinator startup");
  std::vector<domain::OwnedSchedule> schedules;
  for (int i = 0; i < 6; ++i) {
    schedules.push_back(Owned(i % 2 ? bob : alice));
    Check(coordinator.Put(admin, schedules.back(), 0) == Result::ok &&
              coordinator.Run(admin, schedules.back().identity().schedule_id) == Result::ok,
          "owner-bound schedule and durable manual pending request");
  }
  Check(coordinator.Schedules(alice).size() == 3 && coordinator.Schedules(bob).size() == 3 && coordinator.Schedules(admin).size() == 6,
        "ordinary/elevated schedule visibility");
  Check(coordinator.Run(bob, schedules[0].identity().schedule_id) == Result::not_found &&
            coordinator.Remove(bob, schedules[0].identity().schedule_id, 1) == Result::not_found,
        "foreign schedule commands do not disclose records");
  host.on_start_ = [&] {
    const auto state = Disk(fixture.path_);
    size_t accepted = 0;
    for (const auto& pair : state.jobs)
      if (pair.second.status == JobStatus::accepted)
        ++accepted;
    Check(accepted && accepted <= 4, "worker observes durable intent before side effects");
    Check(coordinator.Run(admin, schedules[0].identity().schedule_id) == Result::busy,
          "callback mutation reentry rejected without lock deadlock");
  };
  Check(coordinator.Pump() && coordinator.ActiveWorkers() == 4 && host.controls_.size() == 4 && Disk(fixture.path_).pending.size() == 2,
        "global four-worker cap across both owners with durable retries");
  Check(coordinator.Jobs(admin).size() == 4 && coordinator.Jobs(alice).size() == 2 && coordinator.Jobs(bob).size() == 2,
        "owner-scoped accepted history");
  const auto first_id = host.controls_[0]->record.job_id;
  Check(coordinator.Cancel(bob, first_id) == Result::not_found, "foreign job cancellation denied");
  host.controls_[0]->finish_on_cancel = false;
  store.failure_ = 1;
  Check(coordinator.Cancel(alice, first_id) == Result::unavailable && !host.controls_[0]->cancelled && coordinator.ActiveWorkers() == 4,
        "failed cancel persistence is not acknowledged or dispatched");
  store.failure_ = 0;
  Check(coordinator.Cancel(alice, first_id) == Result::ok && coordinator.ActiveWorkers() == 4 && coordinator.Pump() &&
            host.controls_.size() == 4,
        "cancellation request never releases live worker capacity");
  Check(Disk(fixture.path_).jobs.at(first_id).cancel_requested, "cancel intent is durable before acknowledgement");
  host.controls_[0]->Success();
  Check(coordinator.Pump() && host.controls_[0]->joins == 1 && coordinator.ActiveWorkers() == 4 && host.controls_.size() == 5,
        "join and durable completion precede retry slot reuse");
  auto draft = Edit(schedules[1], [](Object& fields) {
    fields["alias"] = Value(std::string("edited"));
  });
  Check(coordinator.Put(bob, draft, 1) == Result::ok && coordinator.Put(bob, draft, 1) == Result::conflict,
        "revision update and stale draft rejection");
  Check(host.controls_[1]->record.snapshot.definition().fields().at("alias").get<std::string>() == "original",
        "accepted worker snapshot survives live edits");
  Check(coordinator.Remove(bob, schedules[1].identity().schedule_id, 2) == Result::ok && coordinator.ActiveWorkers() == 4,
        "schedule removal retains its accepted worker ownership");
  Check(coordinator.Stop() && coordinator.ActiveWorkers() == 0 && !coordinator.running(), "stop cancels/joins and persists before stopped");
  const auto state = Disk(fixture.path_);
  for (const auto& pair : state.jobs)
    Check(pair.second.status != JobStatus::accepted, "shutdown leaves no uncertain live intent");
  Check(coordinator.Run(admin, schedules[0].identity().schedule_id) == Result::unavailable, "stopped coordinator rejects admission");
  std::cout << "coordinator ownership/admission/revision/shutdown passed\n";
}

void TestRetryAndOneShot() {
  for (int fault = 1; fault <= 3; ++fault) {
    Fixture fixture;
    Store store(fixture.path_);
    Host host;
    TestClock clock;
    DeviceProvider devices;
    Coordinator coordinator(store, host, clock, devices);
    const auto schedule = Owned(alice, {Time(clock.minute_)}, true);
    const auto id = schedule.identity().schedule_id;
    Check(coordinator.Start() && coordinator.Put(alice, schedule, 0) == Result::ok, "one-shot setup");
    host.reject_ = true;
    Check(coordinator.Pump() && Disk(fixture.path_).pending.size() == 1 && host.controls_.empty(),
          "prepare rejection retains matched event");
    const auto before = Read(fixture.path_ + L"\\state\\coordinator.json");
    host.reject_ = false;
    store.failure_ = fault;
    Check(!coordinator.Pump() && host.controls_.size() == 1 && !host.controls_[0]->started &&
              Read(fixture.path_ + L"\\state\\coordinator.json") == before && coordinator.Schedules(alice).size() == 1,
          "unpublished intent cannot start or delete one-shot schedule");
    store.failure_ = 0;
    clock.minute_ += 5;
    host.on_start_ = [&] {
      const auto durable = Disk(fixture.path_);
      Check(!durable.schedules.count(id) && durable.pending.empty() && durable.jobs.size() == 1,
            "one-shot removal, activation and accepted intent publish together");
    };
    Check(coordinator.Pump() && coordinator.ActiveWorkers() == 1 && coordinator.Schedules(alice).empty(),
          "observed rejected minute retries after clock advances");
    Check(coordinator.Jobs(alice)[0].trigger.minute == clock.minute_ - 5, "accepted job retains original event minute");
    Check(coordinator.Stop(), "one-shot worker shutdown");
  }
  Fixture fixture;
  Store store(fixture.path_);
  Host host;
  TestClock clock;
  DeviceProvider devices;
  Coordinator coordinator(store, host, clock, devices);
  const auto schedule = Owned(alice, {Time(clock.minute_)});
  Check(coordinator.Start() && coordinator.Put(alice, schedule, 0) == Result::ok, "retry event setup");
  host.blocked_.insert(alice.sid);
  Check(coordinator.Pump() && Disk(fixture.path_).pending.size() == 1 && coordinator.ActiveWorkers() == 0,
        "unavailable enrollment blocks execution without consuming trigger");
  host.blocked_.clear();
  Check(coordinator.Pump(), "enrollment retry");
  host.controls_[0]->Success();
  Check(coordinator.Pump() && host.controls_.size() == 1, "same-minute timer cannot fire twice after completion");
  clock.minute_ += 10;
  Check(coordinator.Pump() && host.controls_.size() == 1, "no implicit missed-run catch-up");
  Check(coordinator.Stop(), "timer coordinator stopped");
  std::cout << "coordinator rejected retry/atomic one-shot transitions passed\n";
}

void TestUncertainPublication() {
  Fixture fixture;
  Host host;
  TestClock clock;
  DeviceProvider devices;
  bool fail_after_publish = false;
  Store store(fixture.path_, [&](file_ops::Checkpoint checkpoint, const std::wstring&) {
    if (fail_after_publish && checkpoint == file_ops::Checkpoint::output_published)
      throw std::runtime_error("post-commit observer fault");
  });
  Coordinator coordinator(store, host, clock, devices);
  const auto schedule = Owned(alice, {}, true);
  Check(coordinator.Start() && coordinator.Put(alice, schedule, 0) == Result::ok &&
            coordinator.Run(alice, schedule.identity().schedule_id) == Result::ok,
        "uncertain publication setup");
  fail_after_publish = true;
  Check(!coordinator.Pump() && !coordinator.running() && host.controls_.size() == 1 && !host.controls_[0]->started,
        "post-rename failure suspends admission and does not start uncertain job");
  const auto state = Disk(fixture.path_);
  Check(state.schedules.empty() && state.pending.empty() && state.jobs.size() == 1 &&
            state.jobs.begin()->second.status == JobStatus::accepted,
        "committed state remains visible after publication observer failure");
  Check(coordinator.Run(alice, schedule.identity().schedule_id) == Result::unavailable, "uncertain coordinator fails closed");
  std::cout << "coordinator uncertain publication boundary passed\n";
}

void TestCoordinatorDevicesAndFaults() {
  Fixture fixture;
  Store store(fixture.path_);
  Host host;
  TestClock clock;
  size_t reads = 0;
  DeviceProvider devices([&](const std::wstring&, std::wstring* label) {
    ++reads;
    *label = L"Backup Volume";
    return true;
  });
  Coordinator coordinator(store, host, clock, devices);
  const auto device =
      Model({{"type", Value(int64_t{26})}, {"device_state", Value(int64_t{3})}, {"device_name_mask", Value(std::string("Backup*"))}});
  const auto schedule = Owned(bob, {device, device});
  const auto id = schedule.identity().schedule_id;
  Check(coordinator.Start() && coordinator.Put(bob, schedule, 0) == Result::ok, "device schedule setup");
  Check(devices.Post(true, DWORD{1} << 4) && coordinator.Pump(), "service-owned arrival dispatch");
  Check(host.controls_.size() == 1 && host.controls_[0]->record.trigger.context.device_path == L"E:\\", "immutable worker device context");
  Check(Disk(fixture.path_).pending.empty(), "device dispatch selects only the first matching event");
  host.controls_[0]->Success();
  Check(coordinator.Pump(), "device completion");
  host.reject_ = true;
  Check(devices.Post(false, DWORD{1} << 4) && coordinator.Pump() && reads == 1 && Disk(fixture.path_).pending.size() == 1,
        "cached removal retained durably on worker rejection");
  auto edited = Edit(coordinator.Schedules(bob)[0], [&](Object& fields) {
    fields["events"] = Value(Array{Value(Time(clock.minute_ + 20).Save())});
  });
  Check(coordinator.Put(bob, edited, 1) == Result::ok && Disk(fixture.path_).pending.empty(),
        "edit discards stale revision-bound device trigger");
  host.reject_ = false;
  Check(coordinator.Pump() && host.controls_.size() == 1, "stale trigger cannot start an edited schedule");
  Check(coordinator.Run(bob, id) == Result::ok && coordinator.Pump(), "manual retry after edit");
  host.controls_[1]->Success();
  store.failure_ = 1;
  Check(!coordinator.Pump() && coordinator.ActiveWorkers() == 1 &&
            Disk(fixture.path_).jobs.at(host.controls_[1]->record.job_id).status == JobStatus::accepted,
        "failed outcome persistence retains ownership and consumed admission slot");
  store.failure_ = 0;
  Check(coordinator.Pump() && coordinator.ActiveWorkers() == 0 && host.controls_[1]->joins == 2,
        "idempotent collection retries durable outcome");
  host.start_ok_ = false;
  Check(coordinator.Run(bob, id) == Result::ok && coordinator.Pump() && coordinator.ActiveWorkers() == 0,
        "post-intent launch failure is joined and persisted");
  Check(Disk(fixture.path_).jobs.at(host.controls_[2]->record.job_id).status == JobStatus::interrupted && coordinator.Pump() &&
            host.controls_.size() == 3,
        "uncertain launch never silently retries a chain");
  host.start_ok_ = true;
  Check(coordinator.Run(bob, id) == Result::ok && coordinator.Pump(), "malformed completion fixture");
  host.controls_.back()->Success();
  host.controls_.back()->result.actions.push_back({true});
  const auto malformed_id = host.controls_.back()->record.job_id;
  Check(coordinator.Pump() && Disk(fixture.path_).jobs.at(malformed_id).result.error == ERROR_INVALID_DATA &&
            coordinator.ActiveWorkers() == 0,
        "malformed backend result becomes an explicit failure without corrupting durable state");
  host.start_ok_ = true;
  Check(coordinator.Run(bob, id) == Result::ok && coordinator.Pump(), "shutdown failure fixture");
  store.failure_ = 2;
  Check(!coordinator.Stop() && !coordinator.running() && host.controls_.back()->cancelled && host.controls_.back()->joins == 1,
        "shutdown joins workers but cannot report success before state is flushed");
  store.failure_ = 0;
  Check(coordinator.Stop() && coordinator.ActiveWorkers() == 0, "shutdown can finish after storage recovers");
  std::cout << "coordinator device context/edit/launch/outcome/shutdown faults passed\n";
}

Definition Copy(const std::wstring& source, const std::wstring& target) {
  const auto folder = [](const std::wstring& path) {
    return Value(Object{{"type", Value(int64_t{5})},
                        {"alias", Value(Utf8(path))},
                        {"content_only", Value(true)},
                        {"sub_folders", Value(true)},
                        {"filters", Value(Array{})}});
  };
  return Model({{"type", Value(int64_t{17})},
                {"copy_allow_decrypted_destination", Value(false)},
                {"source_folders", Value(Array{folder(source)})},
                {"destination_folders", Value(Array{folder(target)})}});
}

class ProbeRuntime : public engine::WindowsRuntime {
 public:

  ProbeRuntime(Event& entered, Event& release, const std::wstring& path, std::atomic<size_t>& effects)
      : WindowsRuntime(L""), entered_(entered), release_(release), path_(path), effects_(effects) {
  }

  void Emit(const engine::Report&) override {
  }

  FILETIME Now() override {
    return {0, 0x01dc0000};
  }

  bool ExternalAction(const Definition&, const engine::Cancellation& token) override {
    if (token.IsCancelled())
      return false;
    ++effects_;
    return true;
  }

  void Checkpoint(size_t, file_ops::Checkpoint point, const std::wstring&) override {
    if (point != file_ops::Checkpoint::temporary_copied)
      return;
    file_ops::FileHandle other(CreateFileW(path_.c_str(),
                                           GENERIC_READ | GENERIC_WRITE,
                                           FILE_SHARE_READ | FILE_SHARE_WRITE,
                                           nullptr,
                                           OPEN_EXISTING,
                                           FILE_FLAG_OPEN_REPARSE_POINT,
                                           nullptr));
    OVERLAPPED offset = {};
    Check(other.get() != INVALID_HANDLE_VALUE &&
              !LockFileEx(other.get(), LOCKFILE_EXCLUSIVE_LOCK | LOCKFILE_FAIL_IMMEDIATELY, 0, 1, 0, &offset) &&
              GetLastError() == ERROR_LOCK_VIOLATION,
          "production engine file action holds shared native lease during staging");
    entered_.Set();
    Check(release_.Wait(), "bounded staging release");
  }

 private:

  Event& entered_;
  Event& release_;
  std::wstring path_;
  std::atomic<size_t>& effects_;
};

class EngineHost : public WorkerHost {
 public:

  bool Ready(const std::string&) override {
    return true;
  }

  std::unique_ptr<Worker> Prepare(const JobRecord& job, const std::wstring& lease) override {
    return MakeEngineWorker(job, lease, std::make_unique<ProbeRuntime>(entered_, release_, lease, effects_));
  }

  std::unique_ptr<Worker> Recover(const JobRecord&, const std::wstring&) override {
    return {};
  }

  Event entered_, release_;
  std::atomic<size_t> effects_{0};
};

void Drain(Coordinator& coordinator) {
  const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
  while (coordinator.ActiveWorkers() && std::chrono::steady_clock::now() < deadline) {
    Check(coordinator.Pump(), "coordinator poll");
    std::this_thread::sleep_for(std::chrono::milliseconds(5));
  }
  Check(coordinator.ActiveWorkers() == 0, "bounded engine join and durable collection");
}

void TestEngineIntegration() {
  Fixture fixture;
  const auto source = fixture.path_ + L"\\source", target = fixture.path_ + L"\\target";
  Check(CreateDirectoryW(source.c_str(), nullptr) != FALSE, "engine source fixture");
  Write(source + L"\\data", "authoritative bytes");
  Store store(fixture.path_);
  EngineHost host;
  TestClock clock;
  DeviceProvider devices;
  Coordinator coordinator(store, host, clock, devices);
  const auto schedule = Owned(alice, {}, false, {Copy(source, target), Action(Kind::execute)});
  const auto id = schedule.identity().schedule_id;
  Check(coordinator.Start() && coordinator.Put(alice, schedule, 0) == Result::ok && coordinator.Run(alice, id) == Result::ok &&
            coordinator.Pump() && host.entered_.Wait(),
        "production engine worker stages under coordinator ownership");
  auto json = coordinator.Schedules(alice)[0].Save();
  auto& actions = json.at("definition").get<Object>().at("actions").get<Array>();
  actions[0].get<Object>()["copy_verify_contents"] = Value(true);
  std::swap(actions[0], actions[1]);
  auto& ids = json.at("action_ids").get<Array>();
  std::swap(ids[0], ids[1]);
  domain::OwnedSchedule draft;
  Check(domain::OwnedSchedule::Load(json, &draft) && coordinator.Put(alice, draft, 1) == Result::ok,
        "editor can persist while another thread owns native file lease/guards");
  host.release_.Set();
  Drain(coordinator);
  const auto current = coordinator.Schedules(alice)[0];
  const auto& copied = current.definition().children("actions")[1];
  Check(current.identity().revision == 2 && copied.kind() == Kind::copy && copied.fields().at("copy_verify_contents").get<bool>() &&
            copied.fields().at("time_of_last_backup").get<int64_t>() == (int64_t{0x01dc0000} << 32) &&
            current.action_ids()[1] == schedule.action_ids()[0] && host.effects_ == 1 && Read(target + L"\\data") == "authoritative bytes",
        "successful stable-ID progress persists after reorder without losing edited options");
  Check(Disk(fixture.path_).jobs.begin()->second.status == JobStatus::succeeded, "actual engine result durable after join");
  auto forged = Edit(current, [](Object& fields) {
    auto& copy = fields.at("actions").get<Array>()[1].get<Object>();
    copy["time_of_last_backup"] = copy["time_of_last_full_backup"] = Value(int64_t{0});
    copy["backups_since_full_source"] = Value(int64_t{999});
  });
  Check(coordinator.Put(alice, forged, 2) == Result::ok &&
            coordinator.Schedules(alice)[0].definition().children("actions")[1].fields().at("time_of_last_backup").get<int64_t>() ==
                (int64_t{0x01dc0000} << 32) &&
            coordinator.Schedules(alice)[0].definition().children("actions")[1].fields().at("backups_since_full_source").get<int64_t>() !=
                999,
        "configuration draft cannot replace authoritative progress");
  const auto waiting = Owned(bob, {}, false, {Copy(source, fixture.path_ + L"\\never-created"), Action(Kind::power)});
  Check(coordinator.Put(bob, waiting, 0) == Result::ok && coordinator.Run(bob, waiting.identity().schedule_id) == Result::ok,
        "queued native lease fixture");

  class Never : public engine::Cancellation {
   public:

    bool IsCancelled() const override {
      return false;
    }
  } token;

  auto held = CrossProcessFileLease::Acquire(store.lease_path(), token);
  Check(held && coordinator.Pump(), "worker queued behind an independently held cross-process lease");
  std::string job_id;
  for (const auto& job : coordinator.Jobs(bob))
    if (job.status == JobStatus::accepted)
      job_id = job.job_id;
  Check(!job_id.empty() && coordinator.Cancel(bob, job_id) == Result::ok, "queued worker cancellation");
  Drain(coordinator);
  Check(!std::filesystem::exists(fixture.path_ + L"\\never-created") && host.effects_ == 1 &&
            coordinator.Jobs(bob)[0].status == JobStatus::cancelled,
        "cancelled lease wait has no file effects, power or progress advancement");
  held.reset();
  Check(coordinator.Stop(), "production engine coordinator stop");
  std::cout << "coordinator production engine/lease/progress integration passed\n";
}

void TestBoundedBackpressure() {
  Fixture fixture;
  const auto schedule = Owned(alice, {Time(1, 5, 1)});
  CoordinatorState state;
  state.sequence = 1;
  state.schedules.emplace(schedule.identity().schedule_id, ScheduleState{schedule, {-1}});
  for (size_t i = 0; i < kMaximumPending; ++i)
    state.pending.push_back({schedule.identity().schedule_id, 1, 0, static_cast<int64_t>(i + 1), {}});
  {
    Store seed(fixture.path_);
    CoordinatorState empty;
    Check(seed.Open(&empty) && seed.Commit(state).success, "bounded backlog seed");
  }
  Store store(fixture.path_);
  Host host;
  TestClock clock;
  DeviceProvider devices;
  Coordinator coordinator(store, host, clock, devices);
  Check(coordinator.Start() && !coordinator.Pump() && coordinator.ActiveWorkers() == 1 &&
            Disk(fixture.path_).pending.size() == kMaximumPending - 1,
        "capture backpressure reports failure while already durable work still drains");
  Check(host.controls_[0]->record.trigger.minute == 1, "oldest observed trigger retains ownership under full backlog");
  Check(coordinator.Stop(), "bounded backlog shutdown");
  Fixture history;
  const auto old = Owned(alice), next = Owned(bob);
  CoordinatorState full;
  full.sequence = 1;
  full.schedules.emplace(next.identity().schedule_id, ScheduleState{next, {}});
  JobRecord terminal;
  terminal.snapshot = old;
  terminal.trigger = {old.identity().schedule_id, 1, -1, 30000000, {}};
  terminal.status = JobStatus::succeeded;
  terminal.result.success = true;
  terminal.result.actions.push_back({true});
  for (size_t i = 0; i <= kMaximumJobs; ++i) {
    terminal.job_id = NewId();
    full.jobs.emplace(terminal.job_id, terminal);
  }
  std::string too_large;
  Check(!SaveState(full, &too_large), "job count ceiling rejects oversized state before serialization");
  full.jobs.erase(terminal.job_id);
  {
    Store seed(history.path_);
    CoordinatorState empty;
    Check(seed.Open(&empty) && seed.Commit(full).success, "full history seed");
  }
  Store history_store(history.path_);
  Host history_host;
  TestClock history_clock;
  DeviceProvider history_devices;
  Coordinator bounded(history_store, history_host, history_clock, history_devices);
  Check(bounded.Start() && bounded.Run(bob, next.identity().schedule_id) == Result::ok && bounded.Pump() && bounded.ActiveWorkers() == 1 &&
            bounded.Jobs(admin).size() == kMaximumJobs && bounded.Jobs(alice).size() == kMaximumJobs - 1 && bounded.Jobs(bob).size() == 1,
        "full history evicts one terminal record, retains accepted work and preserves per-owner visibility");
  Check(bounded.Stop(), "full-history completion remains persistable");
  std::cout << "coordinator bounded pending backpressure passed\n";
}

class Process {
 public:

  explicit Process(const std::vector<std::wstring>& arguments) {
    wchar_t module[MAX_PATH] = {};
    Check(GetModuleFileNameW(nullptr, module, MAX_PATH) > 0, "child executable path");
    std::wstring command = L"\"" + std::wstring(module) + L"\"";
    for (const auto& argument : arguments) {
      Check(argument.find(L'"') == std::wstring::npos, "child argument quoting");
      command += L" \"" + argument + L"\"";
    }
    STARTUPINFOW startup = {};
    startup.cb = sizeof(startup);
    Check(CreateProcessW(module, &command[0], nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, nullptr, &startup, &info_) != FALSE,
          "isolated child process");
    CloseHandle(info_.hThread);
  }

  ~Process() {
    if (WaitForSingleObject(info_.hProcess, 0) == WAIT_TIMEOUT) {
      TerminateProcess(info_.hProcess, 99);
      WaitForSingleObject(info_.hProcess, 5000);
    }
    CloseHandle(info_.hProcess);
  }

  DWORD Join(DWORD timeout = 10000) {
    Check(WaitForSingleObject(info_.hProcess, timeout) == WAIT_OBJECT_0, "bounded child join");
    DWORD code = 0;
    Check(GetExitCodeProcess(info_.hProcess, &code) != FALSE, "child exit status");
    return code;
  }

  void Kill() {
    Check(TerminateProcess(info_.hProcess, 73) != FALSE, "terminate only owned test child");
    Check(Join() == 73, "owned child termination confirmed");
  }

 private:

  PROCESS_INFORMATION info_ = {};
};

class Token : public engine::Cancellation {
 public:

  bool IsCancelled() const override {
    return cancel_ && WaitForSingleObject(cancel_, 0) == WAIT_OBJECT_0;
  }

  HANDLE cancel_ = nullptr;
};

int ChildLease(int argc, wchar_t** argv) {
  if (argc != 7)
    return 2;
  Token token;
  file_ops::FileHandle acquired(OpenEventW(EVENT_MODIFY_STATE, FALSE, argv[3]));
  file_ops::FileHandle ready(OpenEventW(EVENT_MODIFY_STATE, FALSE, argv[4]));
  file_ops::FileHandle release(OpenEventW(SYNCHRONIZE, FALSE, argv[5]));
  file_ops::FileHandle cancel(OpenEventW(SYNCHRONIZE, FALSE, argv[6]));
  token.cancel_ = cancel.get();
  Check(acquired.get() && ready.get() && release.get() && cancel.get(), "child events open");
  Check(SetEvent(ready.get()) != FALSE, "child ready");
  auto lease = CrossProcessFileLease::Acquire(std::wstring(argv[2]) + L"\\file-actions.lease", token);
  if (!lease)
    return GetLastError() == ERROR_CANCELLED ? 74 : 75;
  Check(SetEvent(acquired.get()) != FALSE, "child acquired");
  return WaitForSingleObject(release.get(), 10000) == WAIT_OBJECT_0 ? 0 : 76;
}

int ChildStress(int argc, wchar_t** argv) {
  if (argc != 3)
    return 2;
  Token token;
  const auto path = std::wstring(argv[2]);
  for (size_t i = 0; i < 20; ++i) {
    auto lease = CrossProcessFileLease::Acquire(path + L"\\file-actions.lease", token);
    if (!lease)
      return 80;
    file_ops::FileHandle sentinel(CreateFileW((path + L"\\lease-sentinel").c_str(),
                                              GENERIC_WRITE | DELETE,
                                              0,
                                              nullptr,
                                              CREATE_NEW,
                                              FILE_ATTRIBUTE_TEMPORARY | FILE_FLAG_DELETE_ON_CLOSE,
                                              nullptr));
    if (sentinel.get() == INVALID_HANDLE_VALUE)
      return 81;
    std::this_thread::yield();
  }
  return 0;
}

int ChildCrash(int argc, wchar_t** argv) {
  if (argc != 4)
    return 2;
  const bool after = std::wstring(argv[3]) == L"after";
  Store store(argv[2], [&](file_ops::Checkpoint checkpoint, const std::wstring&) {
    if (checkpoint == (after ? file_ops::Checkpoint::output_published : file_ops::Checkpoint::temporary_copied))
      ExitProcess(73);
  });
  Host host;
  TestClock clock;
  DeviceProvider devices;
  Coordinator coordinator(store, host, clock, devices);
  if (!coordinator.Start() || !coordinator.Pump())
    return 82;
  return 83;
}

void TestProcessCrash() {
  for (bool after : {false, true}) {
    Fixture fixture;
    const auto schedule = Owned(alice, {}, true, {Action(Kind::remove), Action(Kind::power)});
    // A delete definition accepts an empty source collection at model time. It
    // is never executed: child death occurs at intent publication.
    CoordinatorState state;
    state.sequence = 1;
    state.schedules.emplace(schedule.identity().schedule_id, ScheduleState{schedule, {}});
    state.pending.push_back({schedule.identity().schedule_id, 1, -1, 30000000, {}});
    {
      Store store(fixture.path_);
      CoordinatorState empty;
      Check(store.Open(&empty) && store.Commit(state).success, "crash seed");
    }
    Process child({L"--crash", fixture.path_, after ? L"after" : L"before"});
    Check(child.Join() == 73, "child died at requested durable boundary");
    const auto disk = Disk(fixture.path_);
    Check(after ? (disk.jobs.size() == 1 && disk.schedules.empty() && disk.pending.empty())
                : (disk.jobs.empty() && disk.schedules.size() == 1 && disk.pending.size() == 1),
          "crash sees one complete activation/intent envelope");
    Store reopened(fixture.path_);
    Host host;
    TestClock clock;
    DeviceProvider devices;
    Coordinator recovered(reopened, host, clock, devices);
    Check(recovered.Start() && host.controls_.empty() && recovered.ActiveWorkers() == 0,
          "recovery never silently starts a destructive job");
    const auto jobs = recovered.Jobs(alice);
    Check(after ? (jobs.size() == 1 && jobs[0].status == JobStatus::interrupted && jobs[0].result.error == ERROR_PROCESS_ABORTED)
                : jobs.empty(),
          "accepted job becomes owner-scoped interrupted outcome");
    Check(recovered.Stop(), "recovery shutdown");
  }
  std::cout << "coordinator child-process crash/recovery passed\n";
}

void TestProcessLease() {
  Fixture fixture;
  Store store(fixture.path_);
  CoordinatorState state;
  Check(store.Open(&state), "lease control files");
  Event first_acquired, first_ready, first_release, first_cancel;
  Process first({L"--lease", fixture.path_, first_acquired.name_, first_ready.name_, first_release.name_, first_cancel.name_});
  Check(first_ready.Wait() && first_acquired.Wait(), "first synthetic-owner worker holds lease");
  state.sequence = 1;
  Check(store.Commit(state).success, "durable state remains writable while a worker pins and holds the lease");
  Event second_acquired, second_ready, second_release, second_cancel;
  Process second({L"--lease", fixture.path_, second_acquired.name_, second_ready.name_, second_release.name_, second_cancel.name_});
  Check(second_ready.Wait() && !second_acquired.Wait(100), "other process cannot enter while lease is held");
  second_cancel.Set();
  Check(second.Join() == 74 && !second_acquired.Wait(0), "queued process cancels without acquiring or changing first grant");
  Event third_acquired, third_ready, third_release, third_cancel;
  Process third({L"--lease", fixture.path_, third_acquired.name_, third_ready.name_, third_release.name_, third_cancel.name_});
  Check(third_ready.Wait() && !third_acquired.Wait(100), "cancelled wait did not release a live owner's lease");
  first.Kill();
  Check(third_acquired.Wait(), "kernel lease becomes available after verified owner termination");
  third_release.Set();
  Check(third.Join() == 0, "lease successor graceful exit");
  std::vector<std::unique_ptr<Process>> children;
  for (size_t i = 0; i < 4; ++i)
    children.push_back(std::make_unique<Process>(std::vector<std::wstring>{L"--stress", fixture.path_}));
  for (auto& child : children)
    Check(child->Join() == 0, "cross-process lease stress has no overlapping critical sections");
  Token cancelled;
  Event cancel;
  cancel.Set();
  cancelled.cancel_ = cancel.handle_;
  Check(!CrossProcessFileLease::Acquire(store.lease_path(), cancelled) && GetLastError() == ERROR_CANCELLED,
        "pre-cancelled native lease has no grant");
  std::cout << "coordinator cross-process lease/cancellation/termination stress passed\n";
}

void TestSurvivingWorkerRecovery() {
  Fixture fixture;
  const auto schedule = Owned(bob, {}, true);
  JobRecord job;
  job.job_id = NewId();
  job.snapshot = schedule;
  job.trigger = {schedule.identity().schedule_id, 1, -1, 30000000, {}};
  CoordinatorState state;
  state.sequence = 1;
  state.jobs.emplace(job.job_id, job);
  {
    Store seed(fixture.path_);
    CoordinatorState empty;
    Check(seed.Open(&empty) && seed.Commit(state).success, "surviving worker seed");
  }
  Event acquired, ready, release, cancel;
  Process process({L"--lease", fixture.path_, acquired.name_, ready.name_, release.name_, cancel.name_});
  Check(ready.Wait() && acquired.Wait(), "worker survives previous coordinator");
  bool joined = false;

  class Survivor : public Worker {
   public:

    Survivor(Process& process, bool& joined) : process_(process), joined_(joined) {
    }

    bool Start() override {
      throw std::runtime_error("recovery must not restart worker");
    }

    bool Finished() const override {
      return joined_;
    }

    void Cancel() override {
      process_.Kill();
      joined_ = true;
    }

    engine::JobResult Join() override {
      Check(joined_, "surviving process joined before releasing capacity");
      return {};
    }

   private:

    Process& process_;
    bool& joined_;
  };

  {
    Store store(fixture.path_, [&](file_ops::Checkpoint point, const std::wstring&) {
      if (point == file_ops::Checkpoint::output_published)
        Check(joined, "recovery commits interrupted state only after actual process termination");
    });
    Host host;
    TestClock clock;
    DeviceProvider devices;
    host.recover_ = [&](const JobRecord& record, const std::wstring& lease) {
      Check(record.job_id == job.job_id && record.snapshot.identity().owner_sid == bob.sid && !lease.empty(),
            "owner/job bound recovery request");
      return std::make_unique<Survivor>(process, joined);
    };
    Coordinator coordinator(store, host, clock, devices);
    Check(coordinator.Start() && joined && coordinator.ActiveWorkers() == 0 && host.controls_.empty() &&
              coordinator.Jobs(bob)[0].status == JobStatus::interrupted,
          "startup reconciles surviving worker before new admission");
    Check(coordinator.Stop(), "reconciled coordinator stop");
  }
  // Unknown identity/liveness cannot be treated as an absent worker.
  state.sequence = 3;
  {
    Store seed(fixture.path_);
    CoordinatorState loaded;
    Check(seed.Open(&loaded) && seed.Commit(state).success, "unknown recovery seed");
  }
  {
    Store store(fixture.path_);
    Host host;
    TestClock clock;
    DeviceProvider devices;
    host.recover_ = [](const JobRecord&, const std::wstring&) -> std::unique_ptr<Worker> {
      throw std::runtime_error("unverified owner worker");
    };
    Coordinator coordinator(store, host, clock, devices);
    Check(!coordinator.Start() && !coordinator.running() && Disk(fixture.path_).jobs.at(job.job_id).status == JobStatus::accepted &&
              host.controls_.empty(),
          "unknown survivor fails startup closed and retains uncertain intent");
  }
  std::cout << "coordinator surviving-worker reconciliation passed\n";
}
}  // namespace

int wmain(int argc, wchar_t** argv) {
  std::cout << std::unitbuf;
  try {
    if (argc > 1 && std::wstring(argv[1]) == L"--lease")
      return ChildLease(argc, argv);
    if (argc > 1 && std::wstring(argv[1]) == L"--stress")
      return ChildStress(argc, argv);
    if (argc > 1 && std::wstring(argv[1]) == L"--crash")
      return ChildCrash(argc, argv);
    TestEvents();
    TestCodecAndStore();
    TestAdmissionAndOwnership();
    TestRetryAndOneShot();
    TestUncertainPublication();
    TestCoordinatorDevicesAndFaults();
    TestEngineIntegration();
    TestBoundedBackpressure();
    TestProcessCrash();
    TestProcessLease();
    TestSurvivingWorkerRecovery();
    std::cout << "coordinator passed " << checks
              << " checks across 11 groups; current-token children/synthetic owners, VM qualification pending\n";
    return 0;
  } catch (const std::exception& error) {
    std::cerr << "coordinator regression: " << error.what() << " (win32 " << GetLastError() << ")\n";
    const auto failure = file_ops::GetFailureDiagnostic();
    if (failure.stage)
      std::wcerr << failure.stage << L" " << failure.error << L" " << failure.path << L"\n";
    return 1;
  }
}
