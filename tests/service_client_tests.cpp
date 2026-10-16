#include "stdafx.h"

#include "service_client_tests.h"

#include <iostream>
#include <map>
#include <mutex>
#include <thread>

#include "BackUpDlg.h"
#include "contracts/build_identity.h"
#include "test_support.h"
#include "ui/service_view.h"

namespace {
namespace ct = backup::contracts;
namespace dm = backup::domain;
namespace cl = backup::client;
namespace sv = backup::service;
using Object = picojson::object;
using Array = picojson::array;
using Value = picojson::value;
using Command = ct::Command;
using Status = ct::Status;
const ct::CallerIdentity alice{"S-1-5-21-1001"}, bob{"S-1-5-21-1002"}, admin{"S-1-5-21-1003", true};
std::atomic_size_t checks{0};

void Check(bool condition, const char* message) {
  ++checks;
  if (!condition)
    throw std::runtime_error(message);
}

std::string Text(const Object& object, const char* key) {
  return object.at(key).get<std::string>();
}

dm::OwnedSchedule Owned(const ct::CallerIdentity& owner) {
  dm::Definition definition;
  Check(dm::Definition::Load(
            {{"type", Value(int64_t{3})},
             {"alias", Value(owner.sid)},
             {"active", Value(true)},
             {"actions", Value(Array{Value(Object{{"type", Value(int64_t{0x26})}, {"alias", Value(std::string("pause"))}})})},
             {"events", Value(Array{})}},
            &definition),
        "client fixture definition");
  dm::OwnedSchedule schedule;
  Check(dm::OwnedSchedule::ImportLegacy(definition, owner, sv::NewId(), {sv::NewId()}, "", false, &schedule) == ct::Result::ok,
        "client fixture owner");
  auto json = schedule.Save();
  json["definition"].get<Object>()["active"] = Value(true);
  Check(dm::OwnedSchedule::Load(json, &schedule), "enabled client fixture");
  return schedule;
}

// Isolated DTO server; no task/SCM/backup/process/power effects. All access from
// the background client thread is serialized with explicit test steering.
class Fake {
 public:

  Fake() : epoch_(sv::NewId()) {
    schedules_ = {Owned(alice), Owned(bob)};
  }

  cl::Exchange Exchange() {
    return [this](const ct::Request& request, ct::Response* response, const std::atomic_bool& cancelled, DWORD* error) {
      std::lock_guard<std::mutex> lock(mutex_);
      if (offline_ || cancelled.load()) {
        *error = ERROR_PIPE_NOT_CONNECTED;
        return false;
      }
      *response = {request.request_id, Status::ok, {}};
      if (request.command == Command::hello) {
        response->body = {{"owner_sid", Value(actor_.sid)},
                          {"build", Value(build_)},
                          {"administrator", Value(actor_.elevated_administrator)},
                          {"epoch", Value(epoch_)},
                          {"maximum_frame", Value(int64_t(ct::kMaximumFrame))}};
        return true;
      }
      if (ct::IsMutation(request.command)) {
        requests_.push_back(request);
        const auto old = receipts_.find(request.request_id);
        if (old != receipts_.end()) {
          *response = old->second;
          return true;
        }
        if (reject_ != Status::ok) {
          response->status = reject_;
          reject_ = Status::ok;
          return true;
        }
        const auto id = request.body.count("id") ? Text(request.body, "id") : sv::NewId();
        const auto found = std::find_if(schedules_.begin(), schedules_.end(), [&](const auto& value) {
          return value.identity().schedule_id == id;
        });
        std::string owner = actor_.sid;
        if (request.command != Command::create &&
            (found == schedules_.end() || (!actor_.elevated_administrator && found->identity().owner_sid != actor_.sid))) {
          if (request.command != Command::cancel) {
            response->status = Status::not_found;
            return true;
          }
        }
        if (found != schedules_.end())
          owner = found->identity().owner_sid;
        response->body = {{"id", Value(id)}, {"owner_sid", Value(owner)}};
        if (request.command == Command::update) {
          const auto revision = found->identity().revision;
          if (request.body.at("expected_revision").get<int64_t>() != static_cast<int64_t>(revision)) {
            response->status = Status::conflict;
            response->body.clear();
            return true;
          }
          auto json = found->Save();
          json["definition"] = request.body.at("definition");
          json["action_ids"] = request.body.at("action_ids");
          auto identity = json.at("identity").get<Object>();
          identity["revision"] = Value(static_cast<int64_t>(revision + 1));
          json["identity"] = Value(identity);
          dm::OwnedSchedule updated;
          if (!dm::OwnedSchedule::Load(json, &updated)) {
            response->status = Status::invalid;
            response->body.clear();
            return true;
          }
          *found = updated;
          response->body["revision"] = Value(static_cast<int64_t>(revision + 1));
        } else if (request.command == Command::create) {
          dm::Definition definition;
          Check(dm::Definition::Load(request.body.at("definition").get<Object>(), &definition), "created definition");
          std::vector<std::string> ids(definition.children("actions").size());
          for (auto& action : ids)
            action = sv::NewId();
          dm::OwnedSchedule created;
          Check(dm::OwnedSchedule::ImportLegacy(definition, actor_, id, ids, "", false, &created) == ct::Result::ok, "created owner");
          auto json = created.Save();
          json["definition"] = Value(definition.Save());
          Check(dm::OwnedSchedule::Load(json, &created), "created activation choice");
          schedules_.push_back(created);
          response->body["revision"] = Value(int64_t{1});
        } else if (request.command == Command::remove) {
          schedules_.erase(found);
        } else if (request.command == Command::run) {
          ++runs_;
          jobs_.emplace_back(Object{{"id", Value(sv::NewId())},
                                    {"schedule", Value(found->Save())},
                                    {"status", Value(int64_t{0})},
                                    {"cancel_requested", Value(false)},
                                    {"reporting_failed", Value(false)},
                                    {"error", Value(int64_t{0})},
                                    {"actions", Value(Array{})},
                                    {"live",
                                     Value(Object{{"index", Value(int64_t{0})},
                                                  {"source", Value(std::string("source-file"))},
                                                  {"target", Value(std::string("target-file"))}})}});
        } else if (request.command == Command::cancel) {
          ++cancels_;
        }
        receipts_[request.request_id] = *response;
        if (lose_reply_) {
          lose_reply_ = false;
          offline_ = true;
          *error = ERROR_BROKEN_PIPE;
          return false;
        }
        return true;
      }
      if (request.body.count("release")) {
        response->body = {{"released", Value(true)}};
        return true;
      }
      const auto owner = request.body.count("owner_sid") ? Text(request.body, "owner_sid") : "";
      const auto visible = [&](const std::string& sid) {
        return (actor_.elevated_administrator || actor_.sid == sid) && (owner.empty() || owner == sid);
      };
      Array rows;
      Object owners;
      for (const auto& schedule : schedules_)
        if (visible(schedule.identity().owner_sid)) {
          owners[schedule.identity().owner_sid] = Value(Object{{"ready", Value(true)},
                                                               {"checked", Value(true)},
                                                               {"error", Value(int64_t{0})},
                                                               {"display_name", Value(std::string("fixture-account"))}});
          if (request.command == Command::list)
            rows.emplace_back(schedule.Save());
          else if (request.command == Command::logs)
            rows.emplace_back(Object{{"id", Value(schedule.identity().schedule_id)},
                                     {"owner_sid", Value(schedule.identity().owner_sid)},
                                     {"subject_id", Value(schedule.identity().schedule_id)},
                                     {"kind", Value(std::string("schedule_saved"))},
                                     {"error", Value(int64_t{0})}});
        }
      if (request.command == Command::jobs)
        for (const auto& value : jobs_) {
          dm::OwnedSchedule schedule;
          Check(dm::OwnedSchedule::Load(value.get<Object>().at("schedule").get<Object>(), &schedule), "job owner fixture");
          if (visible(schedule.identity().owner_sid))
            rows.push_back(value);
        }
      response->body = {{"cursor", Value(sv::NewId())},
                        {"items", Value(rows)},
                        {"count", Value(static_cast<int64_t>(rows.size()))},
                        {"next_offset", Value(static_cast<int64_t>(rows.size()))},
                        {"done", Value(true)},
                        {"owner_status", Value(owners)}};
      return true;
    };
  }

  template <class F>
  void Change(F change) {
    std::lock_guard<std::mutex> lock(mutex_);
    change(*this);
  }

  std::mutex mutex_;
  ct::CallerIdentity actor_ = alice;
  std::string epoch_;
  std::string build_ = ct::BuildIdentity();
  bool offline_ = false, lose_reply_ = false;
  Status reject_ = Status::ok;
  int runs_ = 0, cancels_ = 0;
  std::vector<dm::OwnedSchedule> schedules_;
  Array jobs_;
  std::vector<ct::Request> requests_;
  std::map<std::string, ct::Response> receipts_;
};

class Window : public CBackUpDlg {
 public:

  ~Window() override {
    if (::IsWindow(GetSafeHwnd()))
      DestroyWindow();
  }

 protected:

  BOOL OnInitDialog() override {
    CEResizeDialog::OnInitDialog();
    for (int i = 0; i < 3; ++i)
      tab_ctrl_.InsertItem(i, L"fixture");
    return TRUE;
  }
};

void Open(Window& window) {
  const auto resource = FindResource(AfxGetResourceHandle(), MAKEINTRESOURCE(Window::IDD), RT_DIALOG);
  Check(resource != nullptr, "client hidden resource");
  const auto size = SizeofResource(AfxGetResourceHandle(), resource);
  const auto* data = static_cast<const BYTE*>(LockResource(LoadResource(AfxGetResourceHandle(), resource)));
  Check(data && size >= 16, "client resource size");
  std::vector<BYTE> bytes(data, data + size);
  const auto offset = *reinterpret_cast<const WORD*>(data + 2) == 0xffff ? 12 : 0;
  *reinterpret_cast<DWORD*>(bytes.data() + offset) &= ~DWORD(WS_VISIBLE);
  Check(window.CreateIndirect(reinterpret_cast<LPCDLGTEMPLATE>(bytes.data())) != FALSE, "hidden client dialog");
}

template <class Predicate>
void Wait(backup::ui::ServiceView& view, Predicate predicate) {
  const auto until = GetTickCount64() + 5000;
  do {
    view.Tick();
    if (predicate() && !view.Busy())
      return;
    Sleep(1);
  } while (GetTickCount64() < until);
  const auto current = view.Current();
  throw std::runtime_error("client hidden dialog bounded wait after check " + std::to_string(checks.load()) +
                           "; status=" + std::string(ct::StatusName(current.status)) + " error=" + std::to_string(current.error) +
                           " serial=" + std::to_string(current.serial) + " completion=" + std::to_string(current.completion) +
                           " generation=" + std::to_string(current.identity_generation));
}

void Refresh(backup::ui::ServiceView& view) {
  const auto serial = view.Current().serial;
  view.RefreshNow();
  Wait(view, [&] {
    return view.Current().serial > serial && view.Current().snapshot.connected;
  });
}

void Select(CEListCtrl& list, int row = 0) {
  list.SetItemState(row, LVIS_SELECTED, LVIS_SELECTED);
}

void TestViewsAndDrafts() {
  Fake fake;
  Window window;
  Open(window);
  int editors = 0;
  bool accept = true;
  backup::ui::ServiceView view(
      window,
      fake.Exchange(),
      [&](Schedule& draft) {
        ++editors;
        draft.SetAlias(L"edited \u0416 draft");
        return accept ? TRUE : FALSE;
      },
      [](const CString&) {
        return true;
      });
  view.Initialize();
  Wait(view, [&] {
    return view.Current().snapshot.connected;
  });
  Check(window.schedules_list_.GetItemCount() == 1 && window.messages_list_.GetItemCount() == 1 &&
            window.schedules_list_.GetColumnsCount() == 4 && !window.GetDlgItem(IDC_SERVICE_OWNER_FILTER)->IsWindowVisible(),
        "ordinary hidden views own-only without owner controls");
  window.schedules_list_.SetColumnWidth(1, 222);
  Refresh(view);
  Check(window.schedules_list_.GetColumnWidth(1) == 222, "refresh preserves manually resized columns");
  Select(window.schedules_list_);
  fake.Change([](Fake& server) {
    auto concurrent = server.schedules_[0].Save();
    concurrent["identity"].get<Object>()["revision"] = Value(int64_t{2});
    concurrent["definition"].get<Object>()["alias"] = Value(std::string("concurrent edit"));
    Check(dm::OwnedSchedule::Load(concurrent, &server.schedules_[0]), "concurrent editor advances authoritative revision");
  });
  view.Edit();
  Wait(view, [&] {
    return view.Current().completion == 1;
  });
  Check(view.HasDraft() && editors == 1 && window.schedules_list_.GetItemText(0, 1) != L"edited \u0416 draft",
        "conflicting edit retains local draft without publishing UI success");
  Refresh(view);
  accept = false;
  view.Resume();
  Check(view.HasDraft() && editors == 2, "cancelled reopened editor retains prior unsaved draft");
  accept = true;
  view.Resume();
  Wait(view, [&] {
    return view.Current().completion == 2;
  });
  Check(!view.HasDraft(), "accepted revision releases draft");
  Refresh(view);
  Check(window.schedules_list_.GetItemText(0, 1) == L"edited \u0416 draft", "accepted Unicode DTO appears after authoritative refresh");
  fake.Change([&](Fake& server) {
    Check(server.requests_.size() == 2 && server.requests_[0].body.at("expected_revision").get<int64_t>() == 1 &&
              server.requests_.back().body.at("expected_revision").get<int64_t>() == 2 && server.schedules_[0].identity().revision == 3 &&
              server.requests_.back().body.at("action_ids").get<Array>()[0].get<std::string>() == server.schedules_[0].action_ids()[0],
          "draft preserves expected revision and stable action origin");
    server.reject_ = Status::invalid;
  });
  Select(window.schedules_list_);
  view.Edit();
  Wait(view, [&] {
    return view.Current().completion == 3;
  });
  Check(view.HasDraft(), "failed save retains draft");
  view.Discard();
  Check(!view.HasDraft(), "explicit discard releases failed draft");
  Refresh(view);
  Select(window.schedules_list_);
  fake.Change([](Fake& server) {
    server.lose_reply_ = true;
  });
  view.Edit();
  Wait(view, [&] {
    return view.Current().pending;
  });
  Check(view.HasDraft() && !view.Current().snapshot.connected && window.schedules_list_.GetItemCount() == 0 &&
            !window.GetDlgItem(IDC_03_BUTTON_RUNNOW)->IsWindowEnabled(),
        "lost save reply clears rows and disables new effects while retaining draft");
  fake.Change([](Fake& server) {
    server.offline_ = false;
  });
  view.Retry();
  Wait(view, [&] {
    return view.Current().completion == 5;
  });
  Check(!view.HasDraft() && !view.Current().pending, "exact replay acknowledges committed save once");
  fake.Change([](Fake& server) {
    Check(server.requests_.size() == 5 && ct::Serialize(server.requests_[3]) == ct::Serialize(server.requests_[4]),
          "UI retries exact serialized save");
  });
  Refresh(view);
  Select(window.schedules_list_);
  view.Run();
  Wait(view, [&] {
    return view.Current().completion == 6;
  });
  Refresh(view);
  Check(window.actions_list_.GetItemCount() == 1 && window.actions_list_.GetItemText(0, 4).Find(L"source-file") >= 0,
        "job view renders authorized live file report");
  fake.Change([](Fake& server) {
    server.actor_ = admin;
  });
  Refresh(view);
  Check(window.schedules_list_.GetItemCount() == 2 && window.schedules_list_.GetColumnsCount() == 5 &&
            window.actions_list_.GetColumnsCount() == 6 && window.messages_list_.GetColumnsCount() == 4 &&
            window.schedules_list_.GetItemText(1, 4).Find(StringUtils::FromUtf8(bob.sid).c_str()) >= 0 &&
            window.schedules_list_.GetItemText(1, 4).Find(L"fixture-account") >= 0,
        "administrator owner columns span schedules jobs history");
  auto* combo = static_cast<CComboBox*>(window.GetDlgItem(IDC_SERVICE_OWNER_FILTER));
  Check(combo->GetCount() == 3, "administrator owner filter choices");
  combo->SetCurSel(2);
  view.FilterChanged();
  Wait(view, [&] {
    return view.Current().snapshot.owner_filter == bob.sid;
  });
  Check(window.schedules_list_.GetItemCount() == 1 && window.actions_list_.GetItemCount() == 0 && window.messages_list_.GetItemCount() == 1,
        "owner filter scopes all three lists");
  Select(window.schedules_list_);
  fake.Change([](Fake& server) {
    server.reject_ = Status::conflict;
  });
  view.Edit();
  Wait(view, [&] {
    return view.Current().completion == 7;
  });
  fake.Change([](Fake& server) {
    server.actor_ = alice;
  });
  Wait(view, [&] {
    return view.Current().identity_generation == 3;
  });
  Check(!view.HasDraft() && window.schedules_list_.GetItemCount() <= 1 && combo->GetCount() == 0 &&
            (window.schedules_list_.GetItemCount() == 0 || view.Current().snapshot.schedules[0].identity().owner_sid == alice.sid),
        "access downgrade drops draft and foreign rows before new snapshot");
  Refresh(view);
  Check(window.schedules_list_.GetItemCount() == 1 && window.schedules_list_.GetColumnsCount() == 4,
        "reconnect after downgrade restores only own scope");
  fake.Change([](Fake& server) {
    server.offline_ = true;
  });
  Wait(view, [&] {
    return !view.Current().snapshot.connected;
  });
  Check(window.schedules_list_.GetItemCount() == 0 && window.actions_list_.GetItemCount() == 0 && window.messages_list_.GetItemCount() == 0,
        "disconnect clears every list");
  view.Stop();
  fake.Change([](Fake& server) {
    Check(server.runs_ == 1 && server.cancels_ == 0, "detaching client does not cancel service work");
  });
  fake.Change([](Fake& server) {
    server.offline_ = false;
  });
  Window reopened;
  Open(reopened);
  backup::ui::ServiceView second(reopened, fake.Exchange());
  second.Initialize();
  Wait(second, [&] {
    return second.Current().snapshot.connected;
  });
  Check(reopened.actions_list_.GetItemCount() == 1, "reopening client rediscovers ongoing service job");
  second.Stop();
}

void TestRunAllStopsOnAmbiguity() {
  Fake fake;
  fake.actor_ = admin;
  Window window;
  Open(window);
  backup::ui::ServiceView view(window, fake.Exchange());
  view.Initialize();
  Wait(view, [&] {
    return view.Current().snapshot.connected;
  });
  fake.Change([](Fake& server) {
    server.lose_reply_ = true;
  });
  view.RunAll();
  Wait(view, [&] {
    return view.Current().pending;
  });
  fake.Change([](Fake& server) {
    Check(server.runs_ == 1, "run-all stops remaining owners after ambiguous first acceptance");
    server.offline_ = false;
  });
  view.Retry();
  Wait(view, [&] {
    return view.Current().completion == 2;
  });
  Refresh(view);
  fake.Change([](Fake& server) {
    Check(server.runs_ == 1 && server.requests_.size() == 2 && ct::Serialize(server.requests_[0]) == ct::Serialize(server.requests_[1]),
          "reconciling run-all first request never resumes unconfirmed remaining batch");
  });
  view.Stop();
}

void TestRunAllWithUnreadCompletion() {
  Fake fake;
  fake.actor_ = admin;
  Window window;
  Open(window);
  backup::ui::ServiceView view(window, fake.Exchange());
  view.Initialize();
  Wait(view, [&] {
    return view.Current().snapshot.connected;
  });
  Select(window.schedules_list_);
  view.Run();
  const auto until = GetTickCount64() + 5000;
  while (view.Busy() && GetTickCount64() < until)
    Sleep(1);
  Check(!view.Busy() && view.Current().completion == 0, "single-run reply waits for UI consumption");
  view.RunAll();
  Wait(view, [&] {
    return view.Current().completion == 3;
  });
  fake.Change([](Fake& server) {
    Check(server.runs_ == 3 && server.requests_.size() == 3 &&
              Text(server.requests_[0].body, "id") == Text(server.requests_[1].body, "id") &&
              Text(server.requests_[1].body, "id") != Text(server.requests_[2].body, "id"),
          "unread earlier completion cannot consume first run-all entry");
  });
  view.Stop();
}

void TestCommandsAndModalLifetime() {
  Fake fake;
  Window window;
  Open(window);
  bool accept = false;
  backup::ui::ServiceView view(
      window,
      fake.Exchange(),
      [&](Schedule& draft) {
        draft.SetAlias(L"new draft");
        return accept ? TRUE : FALSE;
      },
      [](const CString&) {
        return true;
      });
  view.Initialize();
  Wait(view, [&] {
    return view.Current().snapshot.connected;
  });
  view.New();
  Check(!view.HasDraft(), "cancelled new schedule sends no command");
  fake.Change([](Fake& server) {
    Check(server.requests_.empty(), "new editor cancel has no service effect");
  });
  accept = true;
  Select(window.schedules_list_);
  view.Copy();
  Wait(view, [&] {
    return view.Current().completion == 1;
  });
  Refresh(view);
  Check(!view.HasDraft() && window.schedules_list_.GetItemCount() == 2, "copy schedule creates independently owned DTO");
  fake.Change([](Fake& server) {
    Check(server.requests_[0].command == Command::create && !server.requests_[0].body.count("owner_sid") &&
              server.schedules_[2].identity().owner_sid == alice.sid &&
              server.schedules_[0].action_ids()[0] != server.schedules_[2].action_ids()[0],
          "copied schedule never reuses service identity");
  });
  view.RunAll();
  Wait(view, [&] {
    return view.Current().completion == 3;
  });
  Refresh(view);
  fake.Change([](Fake& server) {
    Check(server.runs_ == 2 && server.requests_[1].command == Command::run && server.requests_[2].command == Command::run &&
              Text(server.requests_[1].body, "id") != Text(server.requests_[2].body, "id"),
          "run all visible submits each selected scope once");
  });
  window.tab_ctrl_.SetCurSel(1);
  view.Edit();
  view.Copy();
  view.New();
  view.Remove();
  Check(!view.HasDraft(), "job tab cannot edit copy create or delete a hidden schedule selection");
  Select(window.actions_list_);
  view.Run();
  Wait(view, [&] {
    return view.Current().completion == 4;
  });
  Refresh(view);
  fake.Change([](Fake& server) {
    Check(server.cancels_ == 1 && server.requests_.back().command == Command::cancel, "job cancel is an explicit service command");
  });
  window.tab_ctrl_.SetCurSel(0);
  Select(window.schedules_list_);
  view.Remove();
  Wait(view, [&] {
    return view.Current().completion == 5;
  });
  Refresh(view);
  fake.Change([](Fake& server) {
    Check(server.requests_.back().command == Command::remove && server.requests_.back().body.count("expected_revision"),
          "schedule delete carries expected revision");
  });
  Check(window.schedules_list_.GetItemCount() == 1, "service deletion appears only through refreshed DTOs");
  view.Stop();
  // Simulate timers pumping a changed authentication mode while the native
  // editor/question is open. Their local copies must outlive cache invalidation.
  for (bool editor : {true, false}) {
    Fake modal;
    modal.actor_ = admin;
    Window parent;
    Open(parent);
    backup::ui::ServiceView* active = nullptr;
    auto change_identity = [&] {
      modal.Change([](Fake& server) {
        server.actor_ = alice;
      });
      active->RefreshNow();
      Wait(*active, [&] {
        return active->Current().identity_generation == 2;
      });
    };
    backup::ui::ServiceView current(
        parent,
        modal.Exchange(),
        [&](Schedule& draft) {
          change_identity();
          draft.SetAlias(L"still owned by modal stack");
          return TRUE;
        },
        [&](const CString&) {
          change_identity();
          return true;
        });
    active = &current;
    current.Initialize();
    Wait(current, [&] {
      return current.Current().snapshot.connected;
    });
    Select(parent.schedules_list_, 1);
    if (editor)
      current.Edit();
    else
      current.Remove();
    Check(!current.HasDraft() && current.Current().snapshot.caller.sid == alice.sid,
          "modal owner/access change invalidates old draft safely");
    modal.Change([](Fake& server) {
      Check(server.requests_.empty(), "modal identity change cannot submit old save or delete");
    });
    current.Stop();
  }
  Check(Core()->GetLanguage()->ActivateLanguage(L"Russian"), "Russian client language");
  CString owner;
  Core()->GetLanguage()->GetString(LNG_SERVICE_OWNER, &owner);
  Check(owner == L"\u0412\u043b\u0430\u0434\u0435\u043b\u0435\u0446", "new Russian client strings preserve Unicode");
  Check(Core()->GetLanguage()->ActivateLanguage(L"English"), "restore client language");
}

class ProductionWindow : public Window {
 public:

  explicit ProductionWindow(Fake& server) : server_(server) {
  }

  backup::ui::ServiceView& Client() {
    return *service_view_;
  }

  BOOL Exit() {
    return OnQueryEndSession();
  }

  void Tick() {
    OnTimer(0);
  }

  int busy_questions_ = 0;

 protected:

  BOOL OnInitDialog() override {
    return CBackUpDlg::OnInitDialog();
  }

  cl::Exchange ServiceExchange() override {
    return server_.Exchange();
  }

  void MinimizeAppWindow() override {
  }

  void ShowAppWindow() override {
  }

  void UpdateTray(DWORD, HICON, LPCWSTR) override {
  }

  void PollUpdater() override {
  }

  void StopUpdater() override {
  }

  BOOL SaveApplicationSettings() override {
    return TRUE;
  }

  BOOL ConfirmBusyExit() override {
    ++busy_questions_;
    return FALSE;
  }

 private:

  Fake& server_;
};

void TestProductionClientLifecycle() {
  class Settings : public CESettingsInterface {
   public:

    HKEY Root() const {
      return StartupRegistryRoot();
    }
  } settings;

  Check(settings.Root() == HKEY_LOCAL_MACHINE, "legacy startup scope remains explicit");
  const bool previous = Core()->ClientOnly();
  Core()->SetClientOnly();

  struct Restore {
    bool mode;

    ~Restore() {
      Core()->SetClientOnly(mode);
    }
  } restore{previous};

  Check(settings.Root() == HKEY_CURRENT_USER, "service-client startup preference uses only current user without registry writes");
  const auto jobs = Core()->GetJobs()->GetSize();
  Schedule schedule;
  schedule.SetActive(TRUE);
  Check(!schedule.StartActions() && Core()->GetJobs()->GetSize() == jobs, "production client rejects local job admission");
  Fake fake;
  ProductionWindow window(fake);
  Open(window);
  Wait(window.Client(), [&] {
    return window.Client().Current().snapshot.connected;
  });
  Select(window.schedules_list_);
  window.Client().Run();
  Wait(window.Client(), [&] {
    return window.Client().Current().completion == 1;
  });
  window.Tick();
  Check(window.Exit() && window.busy_questions_ == 0 && Core()->GetJobs()->GetSize() == jobs,
        "production UI exit neither waits nor prompts for service jobs");
  fake.Change([](Fake& server) {
    Check(server.runs_ == 1 && server.cancels_ == 0, "production UI closing preserves service work");
  });
}
}  // namespace

void RunServiceClientTests() {
  checks = 0;
  const BOOL updates = Core()->GetInterfaceSet()->check_for_updates_;
  Core()->GetInterfaceSet()->check_for_updates_ = FALSE;

  struct Restore {
    BOOL previous;

    ~Restore() {
      Core()->GetInterfaceSet()->check_for_updates_ = previous;
    }
  } restore{updates};

  TestViewsAndDrafts();
  {
    Fake fake;
    cl::Model model(fake.Exchange());
    std::atomic_bool cancelled{false};
    Check(model.Refresh({}, cancelled), "matching installed build connects");
    fake.Change([](Fake& server) {
      server.build_ = "2.0.1.1";
    });
    Check(!model.Refresh({}, cancelled) && !model.snapshot().connected && model.snapshot().schedules.empty() &&
              !model.Mutate(Command::run, {{"id", Value(sv::NewId())}}, cancelled),
          "build mismatch clears cached rows and prevents mutation");
    fake.Change([](Fake& server) {
      Check(server.requests_.empty(), "incompatible client sends no mutation");
    });
  }
  TestRunAllStopsOnAmbiguity();
  TestRunAllWithUnreadCompletion();
  TestCommandsAndModalLifetime();
  TestProductionClientLifecycle();
  std::cout << "service client hidden views drafts replay conflicts owner filters reconnect and detach passed " << checks << " checks\n";
}
