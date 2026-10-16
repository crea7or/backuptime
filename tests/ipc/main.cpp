#include "stdafx.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <future>
#include <iostream>
#include <set>
#include <stdexcept>
#include <thread>

#include "../../client/migration_client.h"
#include "../../client/service_client.h"
#include "../../service/ipc_pipe.h"
#include "../../service/windows_identity.h"

namespace {
namespace ct = backup::contracts;
namespace dm = backup::domain;
namespace en = backup::engine;
namespace sv = backup::service;
using Object = picojson::object;
using Array = picojson::array;
using Value = picojson::value;
using Command = ct::Command;
using Status = ct::Status;
const ct::CallerIdentity alice{"S-1-5-21-1001"}, bob{"S-1-5-21-1002"}, admin{"S-1-5-21-1003", true};
size_t checks = 0;

void Check(bool condition, const char* message) {
  ++checks;
  if (!condition)
    throw std::runtime_error(message);
}

std::string Text(const Object& object, const char* name) {
  return object.at(name).get<std::string>();
}

int64_t Number(const Object& object, const char* name) {
  return object.at(name).get<int64_t>();
}

const Array& Items(const ct::Response& response) {
  return response.body.at("items").get<Array>();
}

class Fixture {
 public:

  Fixture() {
    wchar_t path[MAX_PATH] = {};
    const auto relative = L"..\\..\\tests\\ipc-" + sv::Wide(sv::NewId());
    Check(GetFullPathNameW(relative.c_str(), MAX_PATH, path, nullptr) > 0, "absolute fixture path");
    root_ = path;
    Check(CreateDirectoryW(root_.c_str(), nullptr) != FALSE, "exclusive fixture");
  }

  ~Fixture() {
    std::error_code ignored;
    std::filesystem::remove_all(root_, ignored);
  }

  std::wstring root_;
};

sv::CoordinatorState Disk(const std::wstring& root) {
  std::ifstream stream(root + L"\\state\\coordinator.json", std::ios::binary);
  Check(stream.good(), "read fixture store");
  std::string bytes{std::istreambuf_iterator<char>(stream), std::istreambuf_iterator<char>()};
  sv::CoordinatorState state;
  Check(sv::LoadState(bytes, &state), "valid persisted state");
  return state;
}

Object Definition(const std::string& alias = "schedule") {
  return {{"type", Value(int64_t{3})},
          {"alias", Value(alias)},
          {"active", Value(true)},
          {"actions", Value(Array{Value(Object{{"type", Value(static_cast<int64_t>(dm::Kind::pause))}})})},
          {"events", Value(Array{})}};
}

class Clock : public sv::Clock {
 public:

  int64_t Minute() override {
    return 30000000;
  }
};

struct Control {
  bool done = false, cancelled = false;
  size_t starts = 0;
};

class Worker : public sv::Worker {
 public:

  explicit Worker(std::shared_ptr<Control> control) : control_(std::move(control)) {
  }

  bool Start() override {
    ++control_->starts;
    return true;
  }

  bool Finished() const override {
    return control_->done;
  }

  void Cancel() override {
    control_->done = control_->cancelled = true;
  }

  en::JobResult Join() override {
    Check(control_->done, "join after termination");
    en::JobResult result;
    result.cancelled = control_->cancelled;
    result.error = ERROR_CANCELLED;
    return result;
  }

 private:

  std::shared_ptr<Control> control_;
};

class Host : public sv::WorkerHost {
 public:

  bool Ready(const std::string& owner) override {
    if (on_ready_)
      on_ready_();
    return !blocked_.count(owner);
  }

  std::unique_ptr<sv::Worker> Prepare(const sv::JobRecord&, const std::wstring&) override {
    auto control = std::make_shared<Control>();
    controls_.push_back(control);
    return std::make_unique<Worker>(control);
  }

  std::unique_ptr<sv::Worker> Recover(const sv::JobRecord&, const std::wstring&) override {
    return {};
  }

  std::vector<std::shared_ptr<Control>> controls_;
  std::set<std::string> blocked_;
  std::function<void()> on_ready_;
};

class Store : public sv::CoordinatorStore {
 public:

  explicit Store(const std::wstring& root, file_ops::Observer observer = {}) : CoordinatorStore(root, std::move(observer)) {
  }

  int failure_ = 0;

 protected:

  BOOL Write(HANDLE file, const void* bytes, DWORD size, DWORD* written) override {
    if (failure_ == 1) {
      SetLastError(ERROR_DISK_FULL);
      return FALSE;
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
};

class Harness {
 public:

  explicit Harness(const std::wstring& root, file_ops::Observer observer = {})
      : store_(root, std::move(observer)), coordinator_(store_, host_, clock_, devices_), dispatcher_(coordinator_, [&] {
          return now_;
        }) {
    Check(coordinator_.Start(), "coordinator startup");
  }

  ~Harness() {
    coordinator_.Stop();
  }

  ct::Request Request(Command command, Object body = {}) {
    if (ct::IsMutation(command))
      body["epoch"] = Value(coordinator_.RequestEpoch());
    return {sv::NewId(), command, std::move(body)};
  }

  ct::Response Send(const ct::CallerIdentity& caller, const ct::Request& request) {
    return dispatcher_.Handle(caller, ct::Serialize(request));
  }

  ct::Response Call(const ct::CallerIdentity& caller, Command command, Object body = {}) {
    return Send(caller, Request(command, std::move(body)));
  }

  ct::Response Create(const ct::CallerIdentity& caller, const std::string& alias = "schedule") {
    auto response = Call(caller, Command::create, {{"definition", Value(Definition(alias))}});
    Check(response.status == Status::ok, "create accepted");
    return response;
  }

  std::string Add(const ct::CallerIdentity& caller) {
    return Text(Create(caller).body, "id");
  }

  Store store_;
  Host host_;
  Clock clock_;
  sv::DeviceProvider devices_;
  sv::Coordinator coordinator_;
  uint64_t now_ = 0;
  sv::IpcDispatcher dispatcher_;
};

void TestProtocol() {
  ct::Request request{sv::NewId(), Command::hello, {}}, parsed;
  const auto bytes = ct::Serialize(request);
  const auto frame = ct::Frame(bytes);
  Check(ct::ParseRequest(bytes, &parsed) == Status::ok && parsed.request_id == request.request_id && parsed.command == Command::hello,
        "protocol round trip");
  ct::FrameDecoder decoder;
  size_t consumed = 100;
  Check(decoder.Feed(nullptr, 0, &consumed) == ct::FrameDecoder::Result::more && !consumed, "empty fragment safe");
  for (size_t i = 0; i < frame.size(); ++i) {
    const auto result = decoder.Feed(frame.data() + i, 1, &consumed);
    Check(consumed == 1 && result == (i + 1 == frame.size() ? ct::FrameDecoder::Result::ready : ct::FrameDecoder::Result::more),
          "one-byte fragments");
  }
  Check(decoder.Take() == bytes, "fragmented payload exact");
  auto joined = frame;
  joined.insert(joined.end(), frame.begin(), frame.end());
  Check(decoder.Feed(joined.data(), joined.size(), &consumed) == ct::FrameDecoder::Result::ready && consumed == frame.size() &&
            decoder.Take() == bytes,
        "coalesced frames leave next frame");
  Check(decoder.Feed(joined.data() + consumed, joined.size() - consumed, &consumed) == ct::FrameDecoder::Result::ready &&
            decoder.Take() == bytes,
        "second coalesced frame");
  for (const auto& bad : std::vector<std::vector<uint8_t>>{{0, 0, 0, 0}, {1, 0, 16, 0}, {255, 255, 255, 255}}) {
    ct::FrameDecoder invalid;
    Check(invalid.Feed(bad.data(), bad.size(), &consumed) == ct::FrameDecoder::Result::invalid &&
              invalid.Feed(frame.data(), frame.size(), &consumed) == ct::FrameDecoder::Result::invalid,
          "invalid lengths sticky");
  }
  auto object = picojson::value();
  Check(ct::ParseJson(bytes, &object), "strict JSON fixture");
  auto changed = object.get<Object>();
  changed["version"] = Value(int64_t{2});
  Check(ct::ParseRequest(Value(changed).serialize(), &parsed) == Status::unsupported_version, "unsupported protocol version");
  changed = object.get<Object>();
  changed["command"] = Value(std::string("run_everything"));
  Check(ct::ParseRequest(Value(changed).serialize(), &parsed) == Status::unknown_command, "unknown command");
  changed = object.get<Object>();
  changed["administrator"] = Value(true);
  Check(ct::ParseRequest(Value(changed).serialize(), &parsed) == Status::invalid, "unknown envelope authority rejected");
  for (const auto& invalid : std::vector<std::string>{"{\"a\":1,\"a\":2}",
                                                      "{\"a\":1,\"\\u0061\":2}",
                                                      "\"\\u0000\"",
                                                      "\"\\ud800\"",
                                                      "\"\\udc00\"",
                                                      "\"\\ud800\\u0041\"",
                                                      std::string("\"\xc0\x80\""),
                                                      std::string("\"\xed\xa0\x80\""),
                                                      bytes + "false",
                                                      bytes + std::string(1, '\0')}) {
    Check(!ct::ParseJson(invalid, &object), "invalid Unicode duplicate or trailing JSON rejected");
  }
  Check(!ct::ParseJson(std::string(17, '[') + "0" + std::string(17, ']'), &object), "depth ceiling");
  Check(!ct::ParseJson("\"" + std::string(256 * 1024 + 1, 'a') + "\"", &object), "string ceiling");
  std::string nodes = "[";
  for (size_t i = 0; i < 65537; ++i) {
    if (i)
      nodes += ',';
    nodes += '0';
  }
  nodes += ']';
  Check(!ct::ParseJson(nodes, &object), "node ceiling");
  Check(!ct::ParseJson(std::string(ct::kMaximumFrame + 1, ' '), &object), "frame parser ceiling");
  Check(ct::ParseJson("\"\\ud83d\\ude00\"", &object), "valid surrogate pair");
  for (int index = 0; index <= static_cast<int>(Command::import_configuration); ++index) {
    request.command = static_cast<Command>(index);
    Check(ct::ParseRequest(ct::Serialize(request), &parsed) == Status::ok && parsed.command == request.command, "all command codecs");
  }
  ct::Response response{request.request_id, Status::ok, {}}, response_copy;
  Check(ct::ParseResponse(ct::Serialize(response), &response_copy) && response_copy.request_id == request.request_id, "response codec");
  response.request_id = "forged";
  Check(!ct::ParseResponse(ct::Serialize(response), &response_copy), "response correlation validation");
  std::cout << "ipc strict protocol passed\n";
}

void TestOwnership() {
  Fixture fixture;
  Harness h(fixture.root_);
  const auto a = h.Add(alice), b = h.Add(bob);
  const auto hello = h.Call(alice, Command::hello);
  Check(hello.status == Status::ok && Text(hello.body, "owner_sid") == alice.sid && !hello.body.at("administrator").get<bool>(),
        "hello reflects trusted caller");
  Check(h.Call(alice, Command::hello, {{"owner_sid", Value(bob.sid)}}).status == Status::invalid, "hello spoof rejected");
  const auto own = h.Call(alice, Command::get, {{"id", Value(a)}});
  Check(own.status == Status::ok && Text(own.body.at("identity").get<Object>(), "owner_sid") == alice.sid, "own get");
  Check(h.Call(alice, Command::get, {{"id", Value(b)}}).status == Status::not_found, "foreign get hidden");
  Check(h.Call(admin, Command::get, {{"id", Value(b)}}).status == Status::ok, "administrator get");
  for (Command command : {Command::list, Command::jobs, Command::logs, Command::export_configuration, Command::subscribe}) {
    Check(h.Call(alice, command, {{"owner_sid", Value(bob.sid)}}).status == Status::not_found, "foreign collection scope hidden");
    Check(h.Call(alice, command, {{"administrator", Value(true)}}).status == Status::invalid, "collection authority spoof rejected");
  }
  auto list = h.Call(alice, Command::list);
  Check(list.status == Status::ok && Number(list.body, "count") == 1 && Items(list).size() == 1 &&
            Text(Items(list)[0].get<Object>().at("identity").get<Object>(), "owner_sid") == alice.sid,
        "own count and owner");
  auto all = h.Call(admin, Command::list);
  Check(all.status == Status::ok && Number(all.body, "count") == 2, "administrator all-owner count");
  Check(h.Call(alice, Command::create_for_owner, {{"definition", Value(Definition())}, {"owner_sid", Value(bob.sid)}}).status ==
            Status::not_found,
        "ordinary owner assignment denied");
  auto foreign = h.Call(admin, Command::create_for_owner, {{"definition", Value(Definition())}, {"owner_sid", Value(bob.sid)}});
  Check(foreign.status == Status::ok && Text(foreign.body, "owner_sid") == bob.sid, "administrator owner assignment");
  h.host_.blocked_.insert(bob.sid);
  Check(h.Call(admin, Command::create_for_owner, {{"definition", Value(Definition())}, {"owner_sid", Value(bob.sid)}}).status ==
            Status::unavailable,
        "foreign unready owner fails closed");
  h.host_.blocked_.clear();
  h.host_.on_ready_ = [&] {
    Check(h.coordinator_.Run(alice, a) == sv::CoordinatorResult::busy, "enrollment callback cannot reenter mutation");
  };
  Check(
      h.Call(admin, Command::create_for_owner, {{"definition", Value(Definition())}, {"owner_sid", Value(bob.sid)}}).status == Status::ok &&
          Disk(fixture.root_).pending.empty(),
      "foreign enrollment retains isolated receipt transaction");
  h.host_.on_ready_ = {};

  auto ids = own.body.at("action_ids");
  auto definition = own.body.at("definition").get<Object>();
  definition["alias"] = Value(std::string("edited"));
  Object update{{"id", Value(a)}, {"expected_revision", Value(int64_t{1})}, {"definition", Value(definition)}, {"action_ids", ids}};
  auto changed = h.Call(alice, Command::update, update);
  Check(changed.status == Status::ok && Number(changed.body, "revision") == 2, "revision update");
  Check(h.Call(alice, Command::update, update).status == Status::conflict, "stale revision conflict");
  update["id"] = Value(b);
  Check(h.Call(alice, Command::update, update).status == Status::not_found, "foreign update denied");
  update["id"] = Value(a);
  update["expected_revision"] = Value(int64_t{2});
  update["action_ids"] = Value(Array{Value(sv::NewId())});
  Check(h.Call(alice, Command::update, update).status == Status::invalid, "foreign action identity denied");
  update["action_ids"] = Value(Array{Value(std::string())});
  Check(h.Call(alice, Command::update, update).status == Status::ok, "new action identity assigned by server");
  Check(h.Call(alice, Command::run, {{"id", Value(b)}}).status == Status::not_found, "foreign run denied");
  Check(h.Call(alice, Command::remove, {{"id", Value(b)}, {"expected_revision", Value(int64_t{1})}}).status == Status::not_found,
        "foreign delete denied");
  Check(h.Call(alice, Command::run, {{"id", Value(a)}}).status == Status::ok &&
            h.Call(bob, Command::run, {{"id", Value(b)}}).status == Status::ok && h.coordinator_.Pump(),
        "owner runs admitted");
  auto jobs = h.coordinator_.Jobs(bob);
  Check(jobs.size() == 1, "bob job fixture");
  const auto job = jobs[0].job_id;
  Check(h.Call(alice, Command::get_job, {{"id", Value(job)}}).status == Status::not_found &&
            h.Call(alice, Command::cancel, {{"id", Value(job)}}).status == Status::not_found,
        "foreign job read/cancel denied");
  auto own_jobs = h.Call(alice, Command::jobs);
  Check(own_jobs.status == Status::ok && Number(own_jobs.body, "count") == 1, "owner job count isolation");
  Check(h.Call(bob, Command::get_job, {{"id", Value(job)}}).status == Status::ok &&
            h.Call(admin, Command::cancel, {{"id", Value(job)}}).status == Status::ok,
        "administrator cancellation");
  Check(h.Call(alice, Command::remove, {{"id", Value(a)}, {"expected_revision", Value(int64_t{1})}}).status == Status::conflict,
        "stale removal");
  Check(h.Call(alice, Command::remove, {{"id", Value(a)}, {"expected_revision", Value(int64_t{3})}}).status == Status::ok, "owner removal");
  auto logs = h.Call(alice, Command::logs);
  Check(logs.status == Status::ok && !Items(logs).empty(), "owner log available");
  for (const auto& log : Items(logs))
    Check(Text(log.get<Object>(), "owner_sid") == alice.sid, "all log rows owner scoped");
  for (int index = 0; index <= static_cast<int>(Command::import_configuration); ++index) {
    auto request = h.Request(static_cast<Command>(index));
    request.body["caller"] = Value(bob.sid);
    Check(h.Send(alice, request).status == Status::invalid, "all commands reject unknown identity field");
  }
  Check(h.Call({"invalid", true}, Command::list).status == Status::not_found, "invalid trusted identity rejected");
  std::cout << "ipc every-command ownership and revisions passed\n";
}

void TestSnapshotsAndSubscriptions() {
  Fixture fixture;
  Harness h(fixture.root_);
  h.Add(alice);
  h.Add(alice);
  h.Add(bob);
  auto page = h.Call(alice, Command::list, {{"limit", Value(int64_t{1})}});
  Check(page.status == Status::ok && Number(page.body, "count") == 2 && Items(page).size() == 1 && !page.body.at("done").get<bool>(),
        "first bounded page");
  const auto token = Text(page.body, "cursor");
  Object next{{"cursor", Value(token)}, {"offset", Value(int64_t{1})}, {"limit", Value(int64_t{1})}};
  h.Add(alice);
  auto second = h.Call(alice, Command::list, next), repeat = h.Call(alice, Command::list, next);
  Check(second.status == Status::ok && Number(second.body, "count") == 2 && second.body.at("done").get<bool>() &&
            Value(Items(second)).serialize() == Value(Items(repeat)).serialize() &&
            Items(second)[0].serialize() != Items(page)[0].serialize(),
        "captured page stable and retryable");
  Check(h.Call(bob, Command::list, next).status == Status::cursor_expired &&
            h.Call({alice.sid, true}, Command::list, next).status == Status::cursor_expired,
        "page caller and privilege binding");
  Check(h.Call(alice, Command::jobs, next).status == Status::cursor_expired, "page command binding");
  next["owner_sid"] = Value(alice.sid);
  Check(h.Call(alice, Command::list, next).status == Status::cursor_expired, "page filter binding");
  next.erase("owner_sid");
  next["offset"] = Value(int64_t{9});
  Check(h.Call(alice, Command::list, next).status == Status::invalid, "out of range page offset");
  h.now_ = 30001;
  Check(h.Call(alice, Command::list, next).status == Status::cursor_expired, "snapshot expiry");

  const std::string unicode = sv::Utf8(L"\x0444\x0430\x0439\x043b-\xd83d\xde00");
  h.Create(alice, unicode);
  auto chunk = h.Call(alice, Command::export_configuration, {{"limit", Value(int64_t{37})}});
  Check(chunk.status == Status::ok, "export first chunk");
  std::string exported;
  const auto export_token = Text(chunk.body, "cursor");
  for (size_t iteration = 0;; ++iteration) {
    Check(iteration < 1000 && chunk.status == Status::ok, "bounded export");
    const auto part = Text(chunk.body, "chunk");
    Value parsed;
    Check(ct::ParseJson(Value(part).serialize(), &parsed), "export chunk valid Unicode");
    exported += part;
    if (chunk.body.at("done").get<bool>()) {
      Check(exported.size() == static_cast<size_t>(Number(chunk.body, "total_bytes")), "export byte count");
      break;
    }
    chunk = h.Call(alice,
                   Command::export_configuration,
                   {{"cursor", Value(export_token)}, {"offset", chunk.body.at("next_offset")}, {"limit", Value(int64_t{37})}});
  }
  Value parsed;
  Check(ct::ParseJson(exported, &parsed) && parsed.is<Array>() && parsed.get<Array>().size() == 4 &&
            exported.find(unicode) != std::string::npos && exported.find(bob.sid) == std::string::npos,
        "export owner isolation and contents");
  auto initial = h.Call(alice, Command::subscribe);
  Check(initial.status == Status::ok && Items(initial).empty(), "subscription baseline");
  const auto sub = Text(initial.body, "cursor");
  const auto before = h.coordinator_.Journal(alice).owners.at(alice.sid).sequence;
  h.Add(bob);
  auto quiet = h.Call(alice, Command::subscribe, {{"cursor", Value(sub)}});
  Check(quiet.status == Status::ok && Items(quiet).empty() && Text(quiet.body, "cursor") == sub && Number(quiet.body, "count") == 0,
        "foreign change produces no count or notification");
  h.Add(alice);
  auto update = h.Call(alice, Command::subscribe, {{"cursor", Value(sub)}}),
       again = h.Call(alice, Command::subscribe, {{"cursor", Value(sub)}});
  Check(update.status == Status::ok && Items(update).size() == 1 && Value(Items(update)).serialize() == Value(Items(again)).serialize() &&
            Number(Items(update)[0].get<Object>(), "sequence") == static_cast<int64_t>(before + 1),
        "lost poll response replays owner-local sequence");
  Check(h.Call(bob, Command::subscribe, {{"cursor", Value(sub)}}).status == Status::cursor_expired &&
            h.Call({alice.sid, true}, Command::subscribe, {{"cursor", Value(sub)}}).status == Status::cursor_expired,
        "subscription authority binding");
  sv::IpcDispatcher restarted(h.coordinator_);
  Check(restarted.Handle(alice, ct::Serialize(h.Request(Command::subscribe, {{"cursor", Value(sub)}}))).status == Status::cursor_expired,
        "restart requires fresh cursor");
  // Advance one owner's journal beyond retention without filling schedules.
  for (size_t i = 0; i < 65; ++i)
    Check(h.Call(alice, Command::run, {{"id", Value(sv::NewId())}}).status == Status::not_found, "journal retention fixture");
  Check(h.Call(alice, Command::subscribe, {{"cursor", Value(sub)}}).status == Status::cursor_expired,
        "subscription retention gap explicit");
  h.now_ += 30001;
  Check(h.Call(alice, Command::subscribe, {{"cursor", Value(sub)}}).status == Status::cursor_expired, "subscription deadline");
  for (size_t i = 0; i < 4; ++i)
    Check(h.Call(alice, Command::list).status == Status::ok, "snapshot quota fixture");
  Check(h.Call(alice, Command::list).status == Status::busy, "snapshot quota bounded");
  std::cout << "ipc stable paging export and owner-local reconnect cursors passed\n";
}

void TestDurableReplay() {
  Fixture fixture;
  ct::Request create, run, edit, remove, cancel;
  std::string id, job;
  size_t receipts = 0;
  {
    Harness h(fixture.root_);
    create = h.Request(Command::create, {{"definition", Value(Definition())}});
    const auto response = h.Send(alice, create);
    Check(response.status == Status::ok, "create receipt fixture");
    id = Text(response.body, "id");
    Check(Value(h.Send(alice, create).body).serialize() == Value(response.body).serialize() && h.coordinator_.Schedules(alice).size() == 1,
          "duplicate create exact ID no clone");
    const auto independent = h.Send(bob, create);
    Check(independent.status == Status::ok && Text(independent.body, "id") != id, "request IDs scoped to actor");
    auto changed = create;
    changed.body["definition"] = Value(Definition("different"));
    Check(h.Send(alice, changed).status == Status::request_mismatch, "changed body cannot reuse request ID");
    run = h.Request(Command::run, {{"id", Value(id)}});
    Check(h.Send(alice, run).status == Status::ok && h.Send(alice, run).status == Status::ok && Disk(fixture.root_).pending.size() == 1,
          "duplicate run one durable trigger");
    const auto own = h.Call(alice, Command::get, {{"id", Value(id)}});
    auto definition = own.body.at("definition").get<Object>();
    definition["alias"] = Value(std::string("revision two"));
    edit = h.Request(Command::update,
                     {{"id", Value(id)},
                      {"definition", Value(definition)},
                      {"action_ids", own.body.at("action_ids")},
                      {"expected_revision", Value(int64_t{1})}});
    Check(h.Send(alice, edit).status == Status::ok && h.Send(alice, edit).status == Status::ok &&
              h.coordinator_.Schedules(alice)[0].identity().revision == 2,
          "update retry preserves one revision");
    // Editing removes the previous pending trigger. A distinct run creates the
    // current revision's job; retrying the older run must never recreate it.
    Check(h.coordinator_.Pump() && h.host_.controls_.empty(), "stale pending removed by edit");
    Check(h.Send(alice, run).status == Status::ok && Disk(fixture.root_).pending.empty(), "old successful run not reapplied");
    auto latest = h.Request(Command::run, {{"id", Value(id)}});
    Check(h.Send(alice, latest).status == Status::ok && h.coordinator_.Pump(), "job fixture");
    job = h.coordinator_.Jobs(alice)[0].job_id;
    cancel = h.Request(Command::cancel, {{"id", Value(job)}});
    Check(h.Send(alice, cancel).status == Status::ok && h.Send(alice, cancel).status == Status::ok && h.host_.controls_[0]->cancelled &&
              h.coordinator_.Pump(),
          "cancel retry durable and terminal");
    remove = h.Request(Command::remove, {{"id", Value(id)}, {"expected_revision", Value(int64_t{2})}});
    Check(
        h.Send(alice, remove).status == Status::ok && h.Send(alice, remove).status == Status::ok && h.coordinator_.Schedules(alice).empty(),
        "delete response survives missing target");
    receipts = Disk(fixture.root_).receipts.size();
  }
  {
    Harness h(fixture.root_);
    for (const auto& request : {create, run, edit, remove, cancel})
      Check(h.Send(alice, request).status == Status::ok, "restart replays persisted response");
    Check(h.coordinator_.Schedules(alice).empty() && Disk(fixture.root_).pending.empty() &&
              Disk(fixture.root_).receipts.size() == receipts && h.coordinator_.Pump() && h.host_.controls_.empty(),
          "reconnect retry never repeats completed effects");
    auto expired = create;
    expired.request_id = sv::NewId();
    expired.body["epoch"] = Value(sv::NewId());
    Check(h.Send(alice, expired).status == Status::request_expired && h.coordinator_.Schedules(alice).empty(),
          "unknown epoch cannot apply");
    auto admin_create = h.Request(Command::create_for_owner, {{"definition", Value(Definition())}, {"owner_sid", Value(bob.sid)}});
    Check(h.Send(admin, admin_create).status == Status::ok && h.Send({admin.sid, false}, admin_create).status == Status::not_found,
          "cached admin response inaccessible after downgrade");
  }
  std::cout << "ipc atomic durable mutation replay passed\n";
}

Object ImportBody(const Object& legacy, const std::string& owner, bool confirmed = false) {
  return {{"owner_sid", Value(owner)},
          {"confirm_owner", Value(confirmed)},
          {"source_sha256", Value(sv::Sha256(Value(legacy).serialize()))},
          {"legacy", Value(legacy)}};
}

void TestLegacyMigration() {
  Check(sv::Sha256("") == "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855" &&
            sv::Sha256("abc") == "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad",
        "migration manifest SHA-256 vectors");
  std::ifstream input(L"..\\..\\..\\tests\\fixtures\\domain-legacy.json", std::ios::binary);
  Check(input.good(), "independent migration compatibility fixture");
  const std::string bytes{std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
  sv::LegacyConfiguration golden;
  Check(sv::ParseLegacy(bytes, &golden) && golden.schedules.size() == 1 && golden.schedules[0].children("actions").size() == 9,
        "legacy migration includes every factory action");
  Check(std::find(golden.review.begin(), golden.review.end(), "administrative_power_grant") != golden.review.end() &&
            std::find(golden.review.begin(), golden.review.end(), "owner_session_agent") != golden.review.end() &&
            std::find(golden.review.begin(), golden.review.end(), "owner_profile_hkcu_and_environment") != golden.review.end(),
        "migration marks power/session/profile setup");
  Value parsed;
  Check(ct::ParseJson(bytes, &parsed), "migration fixture JSON");
  const auto original = golden.schedules[0].Save();
  for (const char* authority : {"owner_sid",
                                "identity",
                                "caller_sid",
                                "administrator",
                                "schedule_id",
                                "action_ids",
                                "revision",
                                "actor_sid",
                                "service_sid",
                                "broker_sid",
                                "expected_revision",
                                "elevated_administrator"}) {
    auto bad = parsed.get<Object>();
    bad.at("schedules").get<Array>()[0].get<Object>().at("actions").get<Array>()[0].get<Object>()[authority] = Value(bob.sid);
    auto unchanged = golden;
    Check(!sv::ParseLegacy(bad, &unchanged) && Value(unchanged.schedules[0].Save()).serialize() == Value(original).serialize(),
          "embedded authority rejected without partial output");
  }
  Check(!sv::ParseLegacy(std::string("{\"schedules\":[],\"schedules\":[]}"), &golden) &&
            !sv::ParseLegacy(std::string("{\"schedules\":[]} trailing"), &golden) &&
            !sv::ParseLegacy(Object{{"schedules", Value(Array{})}, {"owner_sid", Value(alice.sid)}}, &golden),
        "duplicate/trailing/root ownership rejected");

  Fixture fixture;
  ct::Request request;
  ct::Response accepted;
  {
    Harness h(fixture.root_);
    h.host_.blocked_.insert(alice.sid);
    auto second = Definition("second schedule");
    auto legacy = parsed.get<Object>();
    legacy.at("schedules").get<Array>().emplace_back(second);
    request = h.Request(Command::import_configuration, ImportBody(legacy, alice.sid));
    Check(h.Call(alice, Command::import_configuration, ImportBody(legacy, bob.sid, true)).status == Status::not_found &&
              h.Call(admin, Command::import_configuration, ImportBody(legacy, bob.sid)).status == Status::not_found &&
              h.coordinator_.Schedules(admin).empty(),
          "foreign owner needs administrator and explicit confirmation");
    auto broken = legacy;
    broken.at("schedules").get<Array>()[1].get<Object>()["type"] = Value(int64_t{6});
    Check(h.Call(alice, Command::import_configuration, ImportBody(broken, alice.sid)).status == Status::invalid &&
              h.coordinator_.Schedules(alice).empty(),
          "invalid final schedule does not import first schedule");
    auto hash = ImportBody(legacy, alice.sid);
    hash["source_sha256"] = Value(std::string(63, 'a'));
    Check(h.Call(alice, Command::import_configuration, hash).status == Status::invalid && h.coordinator_.Schedules(admin).empty(),
          "malformed source digest rejected");
    accepted = h.Send(alice, request);
    const auto schedules = h.coordinator_.Schedules(alice);
    Check(accepted.status == Status::ok && schedules.size() == 2 && h.coordinator_.Schedules(bob).empty() &&
              accepted.body.at("schedule_ids").get<Array>().size() == 2,
          "atomic import accepted for authenticated owner without requiring enrollment");
    auto expected = original;
    expected["active"] = Value(false);
    Check(Value(schedules[0].definition().Save()).serialize() == Value(expected).serialize() &&
              Text(schedules[1].definition().fields(), "alias") == "second schedule" &&
              schedules[0].identity().schedule_id == accepted.body.at("schedule_ids").get<Array>()[0].get<std::string>(),
          "all payload/options/filter/action and collection order preserved with execution disabled");
    Check(h.coordinator_.Pump() && h.host_.controls_.empty() &&
              h.Call(alice, Command::run, {{"id", Value(schedules[0].identity().schedule_id)}}).status == Status::invalid,
          "disabled import cannot run manually or on a trigger");
    Check(Value(h.Send(alice, request).body).serialize() == Value(accepted.body).serialize() && h.coordinator_.Schedules(alice).size() == 2,
          "same-envelope import replay creates no duplicates");
    auto changed = request;
    changed.body["source_sha256"] = Value(std::string(64, 'a'));
    Check(h.Send(alice, changed).status == Status::request_mismatch, "source hash belongs to exact replay envelope");
    const auto foreign = h.Call(admin, Command::import_configuration, ImportBody(legacy, bob.sid, true));
    Check(foreign.status == Status::ok && h.coordinator_.Schedules(bob).size() == 2 && h.coordinator_.Schedules(admin).size() == 4,
          "explicit administrator import binds every record to selected owner");
    const auto exported = sv::ExportLegacy(alice, alice.sid, schedules);
    sv::LegacyConfiguration roundtrip;
    Check(sv::ParseLegacy(exported, &roundtrip) && roundtrip.schedules.size() == 2 &&
              Value(roundtrip.schedules[0].Save()).serialize() == Value(expected).serialize(),
          "owner-scoped legacy export retains data");
    bool denied = false;
    try {
      sv::ExportLegacy(alice, bob.sid, h.coordinator_.Schedules(bob));
    } catch (const std::invalid_argument&) {
      denied = true;
    }
    Check(denied, "ordinary export cannot cross owner boundary");
    denied = false;
    try {
      sv::ExportLegacy(admin, alice.sid, h.coordinator_.Schedules(admin));
    } catch (const std::invalid_argument&) {
      denied = true;
    }
    Check(denied, "mixed-owner legacy export is rejected");
    const auto disk = Disk(fixture.root_);
    Check(disk.schedules.size() == 4 && !disk.receipts.empty() &&
              disk.schedules.at(schedules[0].identity().schedule_id).event_minutes[0] == 36543600,
          "import and receipt durable together with legacy event progress");
  }
  {
    Harness h(fixture.root_);
    Check(Value(h.Send(alice, request).body).serialize() == Value(accepted.body).serialize() && h.coordinator_.Schedules(admin).size() == 4,
          "import receipt survives restart without duplicate schedules");
  }
  for (int failure : {1, 2}) {
    Fixture failed;
    Harness h(failed.root_);
    auto retry = h.Request(Command::import_configuration, ImportBody(parsed.get<Object>(), alice.sid));
    h.store_.failure_ = failure;
    Check(h.Send(alice, retry).status == Status::unavailable && h.coordinator_.Schedules(admin).empty() &&
              Disk(failed.root_).schedules.empty(),
          "write/flush import failure leaves no partial collection");
    h.store_.failure_ = 0;
    Check(h.Send(alice, retry).status == Status::ok && h.coordinator_.Schedules(alice).size() == 1,
          "explicit exact import retry after precommit failure");
  }
  std::cout << "legacy migration atomic ownership payload/order disabled execution replay and store faults passed\n";
}

void TestMigrationClient() {
  namespace client = backup::client;
  const auto epoch = sv::NewId();
  const Object legacy{{"schedules", Value(Array{Value(Definition())})}};
  const auto bytes = Value(legacy).serialize() + "\r\n";
  const auto draft = client::PrepareMigration(bytes, "original selected path", alice, epoch, alice.sid, false);
  const auto resumed = client::ResumeMigration(draft.manifest, bytes, alice);
  Check(ct::Serialize(resumed.request) == ct::Serialize(draft.request) && resumed.count == 1,
        "manifest resumes exact ID/body/epoch and original source hash");
  auto informational = draft.manifest;
  informational["selected_path"] = Value(std::string("C:\\never-opened-on-resume\\not-a-source.json"));
  Check(ct::Serialize(client::ResumeMigration(informational, bytes, alice).request) == ct::Serialize(draft.request),
        "selected path is informational and cannot redirect resume source");
  for (const char* field : {"actor_sid", "administrator", "owner_sid", "source_sha256", "review", "request", "schema_version"}) {
    auto modified = draft.manifest;
    modified[field] = Value(std::string("corrupt"));
    bool rejected = false;
    try {
      client::ResumeMigration(modified, bytes, alice);
    } catch (const std::exception&) {
      rejected = true;
    }
    Check(rejected, "tampered manifest rejected before transport");
  }
  for (auto changed : {bob, ct::CallerIdentity{alice.sid, true}}) {
    bool rejected = false;
    try {
      client::ResumeMigration(draft.manifest, bytes, changed);
    } catch (const std::exception&) {
      rejected = true;
    }
    Check(rejected, "resume refuses actor or elevation changes");
  }
  bool rejected = false;
  try {
    client::ResumeMigration(draft.manifest, bytes + " ", alice);
  } catch (const std::exception&) {
    rejected = true;
  }
  Check(rejected, "resume checks exact source bytes even when JSON meaning is unchanged");
  rejected = false;
  try {
    client::PrepareMigration(bytes, "file", admin, epoch, bob.sid, false);
  } catch (const std::exception&) {
    rejected = true;
  }
  Check(rejected && client::PrepareMigration(bytes, "file", admin, epoch, bob.sid, true).count == 1,
        "administrator draft requires explicit foreign-owner confirmation");
  Array large;
  for (int index = 0; index < 6; ++index) {
    auto definition = Definition(std::to_string(index));
    definition["info"] = Value(std::string(200000, 'x'));
    large.emplace_back(definition);
  }
  const auto document = Value(Object{{"schedules", Value(large)}}).serialize();
  Value parsed;
  sv::LegacyConfiguration offline;
  Check(document.size() > ct::kMaximumFrame && !ct::ParseJson(document, &parsed) && ct::ParseDocumentJson(document, &parsed) &&
            sv::ParseLegacy(document, &offline) && offline.schedules.size() == 6,
        "larger offline document validation does not weaken IPC frame limits");
  rejected = false;
  try {
    client::PrepareMigration(document, "large file", alice, epoch, alice.sid, false);
  } catch (const std::exception&) {
    rejected = true;
  }
  Check(rejected, "online import refuses whole oversized input without splitting or partial sends");
  ct::Response reply{draft.request.request_id,
                     Status::ok,
                     {{"id", Value(sv::NewId())},
                      {"owner_sid", Value(alice.sid)},
                      {"source_sha256", draft.request.body.at("source_sha256")},
                      {"schedule_ids", Value(Array{Value(sv::NewId())})}}};
  Check(client::ValidMigrationReply(draft.request, reply, 1), "checked import acknowledgment");
  for (const char* field : {"id", "owner_sid", "source_sha256", "schedule_ids"}) {
    auto bad = reply;
    bad.body[field] = Value(std::string("invalid"));
    Check(!client::ValidMigrationReply(draft.request, bad, 1), "malformed import acknowledgment cannot release a draft");
  }
  auto duplicate = reply;
  duplicate.body.at("schedule_ids").get<Array>().push_back(duplicate.body.at("schedule_ids").get<Array>()[0]);
  Check(!client::ValidMigrationReply(draft.request, duplicate, 2), "duplicate imported IDs rejected");
  reply.status = Status::request_expired;
  reply.body.clear();
  Check(client::ValidMigrationReply(draft.request, reply, 1), "expired outcome is handled without a new request");
  Fixture fixture;
  Harness harness(fixture.root_);
  harness.Add(alice);
  const auto owned = harness.coordinator_.Schedules(alice)[0];
  const auto exported = client::LegacyExport(Value(Array{Value(owned.Save())}).serialize(), alice, alice.sid);
  Check(sv::ParseLegacy(exported, &offline) && offline.schedules.size() == 1, "client owner-scoped legacy export");
  rejected = false;
  try {
    client::LegacyExport(Value(Array{Value(owned.Save())}).serialize(), bob, bob.sid);
  } catch (const std::exception&) {
    rejected = true;
  }
  Check(rejected, "client refuses foreign-owner rows even in a syntactically valid export");
  std::cout << "migration client immutable manifests identity/digest/reply checks and bounded export passed\n";
}

void TestFaultsAndLedger() {
  for (int failure : {1, 2}) {
    Fixture fixture;
    ct::Request request;
    {
      Harness h(fixture.root_);
      h.Add(alice);
      request = h.Request(Command::run, {{"id", Value(h.coordinator_.Schedules(alice)[0].identity().schedule_id)}});
      const auto before = Disk(fixture.root_);
      h.store_.failure_ = failure;
      Check(h.Send(alice, request).status == Status::unavailable && Disk(fixture.root_).pending.empty() &&
                Disk(fixture.root_).receipts.size() == before.receipts.size(),
            "failed publication has no intent or receipt");
      h.store_.failure_ = 0;
      Check(h.Send(alice, request).status == Status::ok && Disk(fixture.root_).pending.size() == 1,
            "same request safe after precommit failure");
    }
  }
  Fixture fixture;
  bool fail = false;
  ct::Request request;
  std::string id;
  {
    Harness h(fixture.root_, [&](file_ops::Checkpoint point, const std::wstring&) {
      if (fail && point == file_ops::Checkpoint::output_published)
        throw std::runtime_error("lost publication result");
    });
    id = h.Add(alice);
    request = h.Request(Command::run, {{"id", Value(id)}});
    fail = true;
    Check(h.Send(alice, request).status == Status::unavailable && !h.coordinator_.running(), "uncertain publication closes admission");
    const auto state = Disk(fixture.root_);
    Check(state.pending.size() == 1 && state.receipts.back().key.request_id == request.request_id,
          "committed receipt and intent retained together");
    fail = false;
  }
  {
    Harness h(fixture.root_);
    Check(h.Send(alice, request).status == Status::ok && Disk(fixture.root_).pending.size() == 1,
          "lost result reconciled without duplicate");
    auto state = Disk(fixture.root_);
    std::string json;
    Check(sv::SaveState(state, &json), "ledger roundtrip fixture");
    for (int alteration = 0; alteration < 8; ++alteration) {
      auto broken = state;
      if (alteration == 0)
        broken.receipts[0].key.digest = "bad";
      if (alteration == 1)
        broken.receipts.push_back(broken.receipts[0]);
      if (alteration == 2)
        broken.receipts[0].key.epoch = sv::NewId();
      if (alteration == 3)
        broken.changes[0].sequence = 0;
      if (alteration == 4)
        broken.receipts[0].reply["caller"] = Value(alice.sid);
      if (alteration == 5)
        broken.receipts[0].status = Status::request_expired;
      if (alteration == 6)
        broken.receipts[0].reply["id"] = Value(sv::NewId());
      if (alteration == 7)
        broken.receipts[0].owner_sid = bob.sid;
      std::string bytes;
      sv::CoordinatorState rejected;
      Check(sv::SaveState(broken, &bytes) && !sv::LoadState(bytes, &rejected), "malformed ledger fails validation");
    }
    // Legacy schema one loads, then upgrades under the same atomic publication.
    Value legacy;
    Check(ct::ParseJson(json, &legacy), "legacy fixture parse");
    auto object = legacy.get<Object>();
    object.erase("ipc");
    object["schema_version"] = Value(int64_t{1});
    sv::CoordinatorState migrated;
    Check(sv::LoadState(Value(object).serialize(), &migrated) && migrated.request_epoch.empty(), "legacy state remains readable");
  }
  Fixture legacy_fixture;
  {
    sv::CoordinatorState state;
    std::string bytes;
    Check(sv::SaveState(state, &bytes), "startup migration fixture");
    Value value;
    Check(ct::ParseJson(bytes, &value), "startup migration JSON");
    auto old = value.get<Object>();
    old.erase("ipc");
    old["schema_version"] = Value(int64_t{1});
    Check(CreateDirectoryW((legacy_fixture.root_ + L"\\state").c_str(), nullptr) != FALSE, "legacy state directory");
    std::ofstream output(legacy_fixture.root_ + L"\\state\\coordinator.json", std::ios::binary);
    output << Value(old).serialize();
    output.close();
    Check(!output.fail(), "legacy state seed");
  }
  {
    Harness migrated(legacy_fixture.root_);
    Check(ct::IsStableId(migrated.coordinator_.RequestEpoch()) &&
              Disk(legacy_fixture.root_).request_epoch == migrated.coordinator_.RequestEpoch() && migrated.host_.controls_.empty(),
          "startup atomically upgrades legacy epoch without launching effects");
  }
  // Capacity rotation is a single durable operation which never applies the
  // triggering command. Seed receipts rather than making 1024 disk commits.
  Fixture full;
  {
    Store seed(full.root_);
    sv::CoordinatorState state;
    Check(seed.Open(&state), "capacity seed open");
    for (size_t i = 0; i < sv::kMaximumReceipts; ++i) {
      sv::MutationReceipt receipt;
      receipt.key = {sv::NewId(), state.request_epoch, std::string(64, 'a')};
      receipt.actor_sid = receipt.owner_sid = alice.sid;
      receipt.command = Command::run;
      receipt.status = Status::not_found;
      state.receipts.push_back(receipt);
    }
    Check(seed.Commit(state).success, "capacity seed persist");
  }
  {
    Harness h(full.root_);
    const auto previous = h.coordinator_.RequestEpoch();
    const auto create = h.Request(Command::create, {{"definition", Value(Definition())}});
    Check(h.Send(alice, create).status == Status::request_expired && h.coordinator_.RequestEpoch() != previous &&
              h.coordinator_.Schedules(alice).empty() && Disk(full.root_).receipts.empty(),
          "capacity rotation never applies ambiguous request");
    Check(h.Send(alice, create).status == Status::request_expired, "retired request never replayed");
    h.Add(alice);
  }
  std::cout << "ipc publication faults ledger validation and bounded epochs passed\n";
}

ct::CallerIdentity Current() {
  HANDLE token = nullptr;
  Check(OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY | TOKEN_DUPLICATE, &token) != FALSE, "current token");
  ct::CallerIdentity caller;
  DWORD error = 0;
  const bool result = sv::ReadTokenIdentity(token, &caller, &error);
  CloseHandle(token);
  Check(result, "current token identity");
  return caller;
}

sv::PipeOptions Options(const ct::CallerIdentity& caller) {
  sv::PipeOptions options;
  options.name = L"\\\\.\\pipe\\BackUpTimeTest-" + sv::Wide(sv::NewId());
  options.broker_sid = caller.sid;
  options.client_sid = caller.sid == bob.sid ? alice.sid : bob.sid;
  options.timeout_ms = 1000;
  return options;
}

template <typename T>
T Drive(std::future<T>& task, sv::PipeServer& server, sv::IpcDispatcher& dispatcher) {
  const auto until = GetTickCount64() + 5000;
  while (task.wait_for(std::chrono::milliseconds(1)) != std::future_status::ready && GetTickCount64() < until)
    server.Poll(dispatcher);
  const bool ready = task.wait_for(std::chrono::milliseconds(0)) == std::future_status::ready;
  if (!ready)
    server.Stop();
  Check(ready, "bounded native request");
  return task.get();
}

void TestNativePipe() {
  Fixture fixture;
  Harness h(fixture.root_);
  const auto caller = Current();
  const auto options = Options(caller);
  sv::PipeServer server;
  DWORD error = 0;
  Check(server.Start(options, &error), "native pipe start");
  sv::PipeServer squatter;
  Check(!squatter.Start(options, &error) && error != ERROR_SUCCESS, "exclusive first instance rejects existing server");
  sv::PipeClient client({L"", GetCurrentProcess()});
  ct::Response response;
  auto request = h.Request(Command::hello);
  auto operation = std::async(std::launch::async, [&] {
    return client.Call(options.name, request, &response, 2000, nullptr, &error);
  });
  Check(Drive(operation, server, h.dispatcher_) && response.status == Status::ok && Text(response.body, "owner_sid") == caller.sid &&
            response.body.at("administrator").get<bool>() == caller.elevated_administrator,
        "native authenticated hello");
  // Every command uses a new authenticated connection. A retried create over a
  // disconnected pipe returns exactly the committed ID.
  request = h.Request(Command::create, {{"definition", Value(Definition())}});
  auto create = std::async(std::launch::async, [&] {
    return client.Call(options.name, request, &response, 2000, nullptr, &error);
  });
  Check(Drive(create, server, h.dispatcher_) && response.status == Status::ok, "native create");
  const auto id = Text(response.body, "id");
  auto retry = std::async(std::launch::async, [&] {
    return client.Call(options.name, request, &response, 2000, nullptr, &error);
  });
  Check(Drive(retry, server, h.dispatcher_) && Text(response.body, "id") == id && h.coordinator_.Schedules(caller).size() == 1,
        "native reconnect dedup");
  HANDLE thread_token = nullptr;
  Check(!OpenThreadToken(GetCurrentThread(), TOKEN_QUERY, TRUE, &thread_token) && GetLastError() == ERROR_NO_TOKEN,
        "coordinator never impersonated");
  std::atomic_bool cancelled{true};
  response = {};
  error = 0;
  Check(!client.Call(options.name, h.Request(Command::hello), &response, 2000, &cancelled, &error) && error == ERROR_OPERATION_ABORTED,
        "cancel before connection");
  sv::PipeClient untrusted({});
  Check(!untrusted.Call(options.name, h.Request(Command::hello), &response, 1000, nullptr, &error) && error == ERROR_INVALID_PARAMETER,
        "server trust mandatory");
  sv::PipeClient missing({L"BackUpTimeNonexistent-" + sv::Wide(sv::NewId()), nullptr});
  Check(!missing.Call(options.name, h.Request(Command::hello), &response, 1000, nullptr, &error) && server.Queued() == 0,
        "SCM service verification fails before sending bytes");
  // An authenticated but unserved request times out; it must be discarded
  // before a later Poll can perform its mutation.
  const auto before = h.coordinator_.Schedules(caller).size();
  auto queued = h.Request(Command::create, {{"definition", Value(Definition())}});
  error = 0;
  Check(!client.Call(options.name, queued, &response, 150, nullptr, &error) && error == ERROR_TIMEOUT, "client read deadline");
  std::this_thread::sleep_for(std::chrono::milliseconds(1050));
  server.Poll(h.dispatcher_);
  Check(h.coordinator_.Schedules(caller).size() == before, "expired queued request never dispatched");
  auto pending = std::async(std::launch::async, [&] {
    DWORD native_error = 0;
    ct::Response reply;
    return client.Call(options.name, h.Request(Command::hello), &reply, 2000, nullptr, &native_error);
  });
  const auto until = GetTickCount64() + 1000;
  while (!server.Queued() && GetTickCount64() < until)
    std::this_thread::sleep_for(std::chrono::milliseconds(1));
  Check(server.Queued() == 1, "shutdown queued fixture");
  const auto start = GetTickCount64();
  server.Stop();
  Check(GetTickCount64() - start < 1000 && !pending.get(), "shutdown cancels connects reads and queued waits");
  Check(server.Start(options, &error), "server restart same endpoint");
  server.Stop();
  auto invalid = options;
  invalid.name = L"\\\\remote\\pipe\\BackUpTime";
  Check(!server.Start(invalid, &error) && error == ERROR_INVALID_PARAMETER, "remote names rejected");
  invalid = options;
  invalid.connections = 9;
  Check(!server.Start(invalid, &error), "connection resource ceiling");
  std::cout << "ipc native authentication reconnect timeout and shutdown passed\n";
}

void TestSlowAndFragmentedPipe() {
  Fixture fixture;
  Harness h(fixture.root_);
  const auto options = Options(Current());
  sv::PipeServer server;
  DWORD error = 0;
  Check(server.Start(options, &error), "fragment server");
  // Synchronous disposable raw peer deliberately sends one header byte, holding
  // one server instance in a partial read. Another client must remain usable.
  HANDLE raw = CreateFileW(options.name.c_str(), GENERIC_READ | GENERIC_WRITE, 0, nullptr, OPEN_EXISTING, 0, nullptr);
  Check(raw != INVALID_HANDLE_VALUE, "raw slow peer");
  BYTE first = 100;
  DWORD written = 0;
  Check(WriteFile(raw, &first, 1, &written, nullptr) && written == 1, "partial header fixture");
  sv::PipeClient client({L"", GetCurrentProcess()});
  ct::Response response;
  auto request = h.Request(Command::hello);
  auto call = std::async(std::launch::async, [&] {
    return client.Call(options.name, request, &response, 2000, nullptr, &error);
  });
  Check(Drive(call, server, h.dispatcher_) && response.status == Status::ok, "slow peer does not block another client");
  CloseHandle(raw);
  // Exercise full frame fragmentation on the native byte pipe.
  raw = CreateFileW(options.name.c_str(), GENERIC_READ | GENERIC_WRITE, 0, nullptr, OPEN_EXISTING, 0, nullptr);
  Check(raw != INVALID_HANDLE_VALUE, "raw fragmented peer");
  const auto frame = ct::Frame(ct::Serialize(request));
  auto fragmented = std::async(std::launch::async, [raw, frame] {
    for (size_t offset = 0; offset < frame.size();) {
      const DWORD size = static_cast<DWORD>(std::min<size_t>(7, frame.size() - offset));
      DWORD transferred = 0;
      if (!WriteFile(raw, frame.data() + offset, size, &transferred, nullptr) || !transferred)
        return std::string();
      offset += transferred;
    }
    ct::FrameDecoder decoder;
    std::string reply;
    for (;;) {
      BYTE byte = 0;
      DWORD read = 0;
      size_t consumed = 0;
      if (!ReadFile(raw, &byte, 1, &read, nullptr) || read != 1)
        break;
      if (decoder.Feed(&byte, 1, &consumed) == ct::FrameDecoder::Result::ready) {
        reply = decoder.Take();
        break;
      }
    }
    CloseHandle(raw);
    return reply;
  });
  const auto bytes = Drive(fragmented, server, h.dispatcher_);
  Check(ct::ParseResponse(bytes, &response) && response.status == Status::ok && response.request_id == request.request_id,
        "native fragmented frame response");
  // Bad lengths disconnect without dispatching any command.
  raw = CreateFileW(options.name.c_str(), GENERIC_READ | GENERIC_WRITE, 0, nullptr, OPEN_EXISTING, 0, nullptr);
  Check(raw != INVALID_HANDLE_VALUE, "oversized peer");
  const BYTE bad[4] = {1, 0, 16, 0};
  Check(WriteFile(raw, bad, sizeof(bad), &written, nullptr) != FALSE, "oversized write");
  auto invalid = std::async(std::launch::async, [raw] {
    BYTE byte = 0;
    DWORD read = 0;
    const bool closed = !ReadFile(raw, &byte, 1, &read, nullptr) || !read;
    CloseHandle(raw);
    return closed;
  });
  Check(Drive(invalid, server, h.dispatcher_) && !server.Queued(), "oversized native frame rejected before dispatch");
  const auto start = GetTickCount64();
  server.Stop();
  Check(GetTickCount64() - start < 1000, "pending connect cancellation");
  std::cout << "ipc native fragmented frames and slow-client isolation passed\n";
}

class Child {
 public:

  Child() {
    wchar_t executable[MAX_PATH] = {};
    Check(GetModuleFileNameW(nullptr, executable, MAX_PATH) != 0, "child image");
    std::wstring command = L"\"" + std::wstring(executable) + L"\" --hold";
    STARTUPINFOW startup = {};
    startup.cb = sizeof(startup);
    PROCESS_INFORMATION process = {};
    Check(CreateProcessW(executable, command.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, nullptr, &startup, &process),
          "owned idle child");
    CloseHandle(process.hThread);
    process_ = process.hProcess;
  }

  ~Child() {
    TerminateProcess(process_, 0);
    WaitForSingleObject(process_, 5000);
    CloseHandle(process_);
  }

  HANDLE get() const {
    return process_;
  }

 private:

  HANDLE process_ = nullptr;
};

std::string RawReply(HANDLE raw) {
  ct::FrameDecoder decoder;
  for (;;) {
    BYTE bytes[4096] = {};
    DWORD read = 0;
    size_t consumed = 0;
    if (!ReadFile(raw, bytes, sizeof(bytes), &read, nullptr) || !read)
      return {};
    if (decoder.Feed(bytes, read, &consumed) == ct::FrameDecoder::Result::ready)
      return decoder.Take();
  }
}

class RawPeer {
 public:

  explicit RawPeer(const std::wstring& name) {
    pipe_ = CreateFileW(name.c_str(), GENERIC_READ | GENERIC_WRITE, 0, nullptr, OPEN_EXISTING, 0, nullptr);
    Check(pipe_ != INVALID_HANDLE_VALUE, "raw peer connect");
  }

  ~RawPeer() {
    if (pipe_ != INVALID_HANDLE_VALUE)
      CloseHandle(pipe_);
  }

  HANDLE get() const {
    return pipe_;
  }

  void Send(const ct::Request& request) {
    const auto frame = ct::Frame(ct::Serialize(request));
    DWORD written = 0;
    Check(WriteFile(pipe_, frame.data(), static_cast<DWORD>(frame.size()), &written, nullptr) && written == frame.size(), "raw peer frame");
  }

 private:

  HANDLE pipe_ = INVALID_HANDLE_VALUE;
};

void WaitQueued(sv::PipeServer& server) {
  const auto until = GetTickCount64() + 1000;
  while (!server.Queued() && GetTickCount64() < until)
    std::this_thread::sleep_for(std::chrono::milliseconds(1));
  Check(server.Queued() == 1, "one queued native request");
}

void TestBackpressureAndTrust() {
  Fixture fixture;
  Harness h(fixture.root_);
  auto options = Options(Current());
  options.queued_requests = 1;
  sv::PipeServer server;
  DWORD error = 0;
  Check(server.Start(options, &error), "bounded queue server");
  Child child;
  sv::PipeClient wrong({L"", child.get()});
  ct::Response reply;
  Check(!wrong.Call(options.name, h.Request(Command::hello), &reply, 1000, nullptr, &error) && error == ERROR_ACCESS_DENIED &&
            !server.Queued(),
        "wrong pinned server process rejected before sending bytes");
  sv::PipeClient ambiguous({L"both", GetCurrentProcess()});
  Check(!ambiguous.Call(options.name, h.Request(Command::hello), &reply, 1000, nullptr, &error) && error == ERROR_INVALID_PARAMETER,
        "ambiguous trust sources rejected");
  {
    RawPeer first(options.name);
    first.Send(h.Request(Command::hello));
    WaitQueued(server);
    RawPeer second(options.name);
    second.Send(h.Request(Command::hello));
    auto busy = std::async(std::launch::async, [&] {
      return RawReply(second.get());
    });
    const bool ready = busy.wait_for(std::chrono::milliseconds(700)) == std::future_status::ready;
    if (!ready)
      server.Stop();
    Check(ready && ct::ParseResponse(busy.get(), &reply) && reply.status == Status::busy && server.Queued() == 1,
          "full queue responds busy without coordinator dispatch");
    Check(server.Poll(h.dispatcher_) == 1, "coordinator bounded drain");
    auto response = std::async(std::launch::async, [&] {
      return RawReply(first.get());
    });
    Check(ct::ParseResponse(Drive(response, server, h.dispatcher_), &reply) && reply.status == Status::ok,
          "queued peer completes after drain");
  }
  // Abandoned envelopes still count toward Poll's batch budget; a stream of
  // disconnects must not monopolize the coordinator loop.
  server.Stop();
  options.queued_requests = 16;
  Check(server.Start(options, &error), "poll budget server");
  {
    RawPeer abandoned(options.name);
    abandoned.Send(h.Request(Command::hello));
    WaitQueued(server);
  }
  std::this_thread::sleep_for(std::chrono::milliseconds(80));
  {
    RawPeer valid(options.name);
    valid.Send(h.Request(Command::hello));
    const auto until = GetTickCount64() + 1000;
    while (server.Queued() != 2 && GetTickCount64() < until)
      std::this_thread::sleep_for(std::chrono::milliseconds(1));
    Check(server.Queued() == 2 && server.Poll(h.dispatcher_, 1) == 0 && server.Queued() == 1,
          "abandoned request consumes exactly one poll budget slot");
    Check(server.Poll(h.dispatcher_, 1) == 1, "valid request waits for next batch");
    auto result = std::async(std::launch::async, [&] {
      return RawReply(valid.get());
    });
    Check(ct::ParseResponse(Drive(result, server, h.dispatcher_), &reply) && reply.status == Status::ok, "budget preserves next request");
  }
  // A cancellation closes the connection. The transport observes it while
  // queued and discards the envelope; no delayed mutation enters the scheduler.
  std::atomic_bool cancelled{false};
  sv::PipeClient client({L"", GetCurrentProcess()});
  auto request = h.Request(Command::create, {{"definition", Value(Definition())}});
  auto cancellation = std::async(std::launch::async, [&] {
    return client.Call(options.name, request, &reply, 2000, &cancelled, &error);
  });
  WaitQueued(server);
  cancelled.store(true);
  Check(!cancellation.get() && error == ERROR_OPERATION_ABORTED, "in-flight client cancellation");
  std::this_thread::sleep_for(std::chrono::milliseconds(80));
  server.Poll(h.dispatcher_);
  Check(h.coordinator_.Schedules(Current()).empty(), "disconnected queued mutation skipped");
  server.Stop();

  // Force the server into an overlapped response write with a peer that does
  // not drain it. Stop must cancel that write rather than flushing the pipe.
  const auto large = h.Create(Current(), std::string(200000, 'x'));
  options.queued_requests = 16;
  Check(server.Start(options, &error), "slow reader server");
  RawPeer reader(options.name);
  reader.Send(h.Request(Command::get, {{"id", large.body.at("id")}}));
  WaitQueued(server);
  Check(server.Poll(h.dispatcher_) == 1, "large response dispatched");
  std::this_thread::sleep_for(std::chrono::milliseconds(30));
  const auto start = GetTickCount64();
  server.Stop();
  Check(GetTickCount64() - start < 1000, "stop cancels blocked response write");
  std::cout << "ipc wrong-process trust queue backpressure and cancellation passed\n";
}

int ChildCrash(int argc, wchar_t** argv) {
  if (argc != 4)
    return 2;
  const auto request_path = std::wstring(argv[3]);
  std::ifstream input(request_path, std::ios::binary);
  const std::string bytes{std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
  Harness h(argv[2], [](file_ops::Checkpoint checkpoint, const std::wstring&) {
    if (checkpoint == file_ops::Checkpoint::output_published)
      TerminateProcess(GetCurrentProcess(), 73);
  });
  h.dispatcher_.Handle(alice, bytes);
  return 3;
}

void TestCrashReplay() {
  Fixture fixture;
  ct::Request request;
  {
    Harness h(fixture.root_);
    const auto id = h.Add(alice);
    request = h.Request(Command::run, {{"id", Value(id)}});
  }
  const auto request_path = fixture.root_ + L"\\request.json";
  {
    std::ofstream output(request_path, std::ios::binary);
    output << ct::Serialize(request);
    Check(output.good(), "crash request fixture");
  }
  wchar_t executable[MAX_PATH] = {};
  Check(GetModuleFileNameW(nullptr, executable, MAX_PATH) != 0, "test image");
  std::wstring command = L"\"" + std::wstring(executable) + L"\" --crash \"" + fixture.root_ + L"\" \"" + request_path + L"\"";
  STARTUPINFOW startup = {};
  startup.cb = sizeof(startup);
  PROCESS_INFORMATION process = {};
  Check(CreateProcessW(executable, command.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, nullptr, &startup, &process),
        "crash child");
  CloseHandle(process.hThread);
  const DWORD waited = WaitForSingleObject(process.hProcess, 5000);
  if (waited != WAIT_OBJECT_0) {
    TerminateProcess(process.hProcess, 99);
    WaitForSingleObject(process.hProcess, 5000);
  }
  DWORD code = 0;
  GetExitCodeProcess(process.hProcess, &code);
  CloseHandle(process.hProcess);
  Check(waited == WAIT_OBJECT_0 && code == 73, "child killed after commit before reply");
  {
    Harness h(fixture.root_);
    Check(h.Send(alice, request).status == Status::ok && Disk(fixture.root_).pending.size() == 1 && h.coordinator_.Pump() &&
              h.host_.controls_.size() == 1 && h.host_.controls_[0]->starts == 1,
          "crash retry launches one job");
    Check(h.Send(alice, request).status == Status::ok && h.coordinator_.Pump() && h.host_.controls_.size() == 1 &&
              Disk(fixture.root_).pending.empty(),
          "retry after admission still no duplicate");
  }
  std::cout << "ipc child-process death after commit before reply passed\n";
}

void TestServiceClientModel() {
  Fixture fixture;
  Harness h(fixture.root_);
  const auto own = h.Add(alice), foreign = h.Add(bob);
  ct::CallerIdentity actor = alice;
  std::atomic_bool cancelled{false};
  bool lose_reply = false, corrupt_owner = false, mismatch = false, expire = false;
  std::vector<std::string> mutations;
  h.dispatcher_.SetOwnerStatus([](const std::string&) {
    return Object{{"ready", Value(true)}, {"checked", Value(true)}, {"error", Value(int64_t{0})}};
  });
  h.dispatcher_.SetJobProgress([](const std::string& id) {
    return Object{{"source", Value(id)}};
  });
  const auto exchange = [&](const ct::Request& request, ct::Response* response, const std::atomic_bool&, DWORD* error) {
    if (ct::IsMutation(request.command))
      mutations.push_back(ct::Serialize(request));
    *response = h.Send(actor, request);
    if (ct::IsMutation(request.command) && lose_reply) {
      lose_reply = false;
      *error = ERROR_BROKEN_PIPE;
      return false;
    }
    if (ct::IsMutation(request.command) && expire) {
      expire = false;
      response->status = Status::request_expired;
      response->body.clear();
    }
    if (request.command == Command::list && !request.body.count("release") && corrupt_owner) {
      corrupt_owner = false;
      auto rows = response->body.at("items").get<Array>();
      rows[0] = Value(h.coordinator_.Schedules(bob)[0].Save());
      response->body["items"] = Value(rows);
    }
    if (mismatch) {
      mismatch = false;
      response->request_id = sv::NewId();
    }
    return true;
  };
  backup::client::Model model(exchange);
  for (int i = 0; i < 20; ++i)
    Check(model.Refresh("", cancelled) && model.snapshot().schedules.size() == 1 &&
              model.snapshot().schedules[0].identity().schedule_id == own,
          "client repeated refresh releases bounded snapshots and remains own-only");
  Check(model.snapshot().owners.size() == 1 && model.identity_generation() == 1, "client owner readiness isolation");
  lose_reply = true;
  Check(!model.Mutate(Command::run, {{"id", Value(own)}}, cancelled) && model.pending() && !model.snapshot().connected &&
            model.snapshot().schedules.empty() && Disk(fixture.root_).pending.size() == 1,
        "ambiguous run clears cached rows and preserves request");
  Check(!model.Mutate(Command::run, {{"id", Value(own)}}, cancelled) && mutations.size() == 1, "pending request blocks new effects");
  Check(model.Retry(cancelled) && !model.pending() && mutations.size() == 2 && mutations[0] == mutations[1] &&
            Disk(fixture.root_).pending.size() == 1,
        "explicit retry preserves exact id body epoch and no duplicate run");
  Check(h.coordinator_.Pump() && h.host_.controls_.size() == 1 && model.Refresh("", cancelled) && model.snapshot().jobs.size() == 1,
        "client reconstructs accepted jobs after reconnect");
  Check(model.snapshot().jobs[0].get<Object>().at("live").get<Object>().at("source").get<std::string>() ==
            model.snapshot().jobs[0].get<Object>().at("id").get<std::string>(),
        "authorized job pages capture current progress callback");
  const auto mutation_count = mutations.size();
  Check(!model.Mutate(Command::create, {{"definition", Value(std::string(ct::kMaximumFrame, 'x'))}}, cancelled) && !model.pending() &&
            mutations.size() == mutation_count,
        "oversized local mutation is rejected before transport without ambiguous pending state");
  {
    backup::client::Model reopened(exchange);
    Check(reopened.Refresh("", cancelled) && reopened.snapshot().jobs.size() == 1 && !h.host_.controls_[0]->cancelled,
          "closing and reopening client does not cancel accepted work");
  }
  auto schedule = model.snapshot().schedules[0];
  Array ids;
  for (const auto& id : schedule.action_ids())
    ids.emplace_back(id);
  auto changed = schedule.definition();
  Check(changed.SetField("alias", Value(std::string("concurrent"))), "concurrent definition");
  Object update{
      {"id", Value(own)}, {"expected_revision", Value(int64_t{1})}, {"definition", Value(changed.Save())}, {"action_ids", Value(ids)}};
  Check(h.Call(alice, Command::update, update).status == Status::ok, "second editor changes revision");
  Check(!model.Mutate(Command::update, update, cancelled) && model.status() == Status::conflict && !model.pending(),
        "stale draft cannot overwrite service revision");
  Check(model.Refresh("", cancelled) && model.snapshot().schedules[0].identity().revision == 2,
        "conflict refresh sees authoritative version");
  corrupt_owner = true;
  Check(!model.Refresh("", cancelled) && model.snapshot().schedules.empty() && !model.snapshot().connected,
        "foreign schedule in otherwise valid page invalidates entire client cache");
  Check(model.Refresh("", cancelled), "recover after corrupt page");
  const auto initial = h.Call(alice, Command::list);
  const auto cursor = Text(initial.body, "cursor");
  const Object release{{"cursor", Value(cursor)}, {"release", Value(true)}};
  Check(h.Call(bob, Command::list, release).status == Status::cursor_expired &&
            h.Call(alice, Command::jobs, release).status == Status::cursor_expired,
        "snapshot release is actor and command bound");
  Check(
      h.Call(alice, Command::list, release).status == Status::ok && h.Call(alice, Command::list, release).status == Status::cursor_expired,
      "explicit release frees captured snapshot");
  lose_reply = true;
  Check(!model.Mutate(Command::run, {{"id", Value(own)}}, cancelled) && model.pending(), "identity change pending fixture");
  const auto sent = mutations.size();
  actor = admin;
  Check(!model.Retry(cancelled) && !model.pending() && model.identity_generation() == 2 && mutations.size() == sent,
        "identity or elevation change discards pending command without replay");
  Check(model.Refresh("", cancelled) && model.snapshot().schedules.size() == 2 && model.snapshot().owners.size() == 2,
        "administrator receives all owners");
  Check(model.Refresh(bob.sid, cancelled) && model.snapshot().schedules.size() == 1 &&
            model.snapshot().schedules[0].identity().schedule_id == foreign && model.snapshot().jobs.empty(),
        "server owner filter applies to every client view");
  actor = alice;
  Check(!model.Refresh(bob.sid, cancelled) && model.snapshot().jobs.empty() && model.snapshot().owners.empty(),
        "downgrade cannot retain foreign filters or counts");
  Check(model.Refresh("", cancelled), "ordinary reconnect");
  mismatch = true;
  Check(!model.Refresh("", cancelled) && !model.snapshot().connected, "mismatched response id clears visible data");
  Check(model.Refresh("", cancelled), "refresh before expiry");
  expire = true;
  Check(!model.Mutate(Command::run, {{"id", Value(own)}}, cancelled) && model.status() == Status::request_expired && !model.pending(),
        "expired receipt never regenerates an execution request");
  cancelled.store(true);
  Check(!model.Refresh("", cancelled) && model.snapshot().schedules.empty(), "cancelled client refresh publishes no stale rows");
  std::atomic_bool entered{false}, detached{false};
  const auto ui_thread = std::this_thread::get_id();
  backup::client::Session session([&](const ct::Request&, ct::Response*, const std::atomic_bool& stop, DWORD* error) {
    detached.store(std::this_thread::get_id() != ui_thread);
    entered.store(true);
    while (!stop.load())
      std::this_thread::sleep_for(std::chrono::milliseconds(1));
    *error = ERROR_CANCELLED;
    return false;
  });
  Check(session.Refresh(), "asynchronous client starts refresh");
  const auto until = GetTickCount64() + 3000;
  while (!entered.load() && GetTickCount64() < until)
    std::this_thread::sleep_for(std::chrono::milliseconds(1));
  Check(entered.load() && detached.load() && session.Read().busy && !session.Refresh(), "single background transport keeps UI nonblocking");
  session.Stop();
  Check(!session.Read().busy && !session.Read().snapshot.connected && !h.host_.controls_[0]->cancelled,
        "stop joins only client I/O and preserves service work");
  std::cout << "service client snapshots ownership explicit replay revision conflicts and detach passed\n";
}
}  // namespace

int wmain(int argc, wchar_t** argv) {
  std::cout << std::unitbuf;
  try {
    if (argc > 1 && std::wstring(argv[1]) == L"--hold") {
      Sleep(10000);
      return 0;
    }
    if (argc > 1 && std::wstring(argv[1]) == L"--crash")
      return ChildCrash(argc, argv);
    TestProtocol();
    TestOwnership();
    TestSnapshotsAndSubscriptions();
    TestDurableReplay();
    TestLegacyMigration();
    TestMigrationClient();
    TestFaultsAndLedger();
    TestNativePipe();
    TestSlowAndFragmentedPipe();
    TestBackpressureAndTrust();
    TestCrashReplay();
    TestServiceClientModel();
    std::cout << "ipc passed " << checks << " checks across 12 groups; current-token pipes/synthetic owners, VM qualification pending\n";
    return 0;
  } catch (const std::exception& error) {
    std::cerr << "ipc regression: " << error.what() << " (win32 " << GetLastError() << ")\n";
    return 1;
  }
}
