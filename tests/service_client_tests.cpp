#include "stdafx.h"

#include "service_client_tests.h"

#include <iostream>
#include <map>
#include <mutex>
#include <thread>

#include "BackUpDlg.h"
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

  Fake() : epoch(sv::NewId()) {
    schedules = {Owned(alice), Owned(bob)};
  }

  cl::Exchange Exchange() {
    return [this](const ct::Request& request, ct::Response* response, const std::atomic_bool& cancelled, DWORD* error) {
      std::lock_guard<std::mutex> lock(mutex);
      if (offline || cancelled.load()) {
        *error = ERROR_PIPE_NOT_CONNECTED;
        return false;
      }
      *response = {request.request_id, Status::ok, {}};
      if (request.command == Command::hello) {
        response->body = {{"owner_sid", Value(actor.sid)},
                          {"administrator", Value(actor.elevated_administrator)},
                          {"epoch", Value(epoch)},
                          {"maximum_frame", Value(int64_t(ct::kMaximumFrame))}};
        return true;
      }
      if (ct::IsMutation(request.command)) {
        requests.push_back(request);
        const auto old = receipts.find(request.request_id);
        if (old != receipts.end()) {
          *response = old->second;
          return true;
        }
        if (reject != Status::ok) {
          response->status = reject;
          reject = Status::ok;
          return true;
        }
        const auto id = request.body.count("id") ? Text(request.body, "id") : sv::NewId();
        const auto found = std::find_if(schedules.begin(), schedules.end(), [&](const auto& value) {
          return value.identity().schedule_id == id;
        });
        std::string owner = actor.sid;
        if (request.command != Command::create &&
            (found == schedules.end() || (!actor.elevated_administrator && found->identity().owner_sid != actor.sid))) {
          if (request.command != Command::cancel) {
            response->status = Status::not_found;
            return true;
          }
        }
        if (found != schedules.end())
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
          Check(dm::OwnedSchedule::ImportLegacy(definition, actor, id, ids, "", false, &created) == ct::Result::ok, "created owner");
          auto json = created.Save();
          json["definition"] = Value(definition.Save());
          Check(dm::OwnedSchedule::Load(json, &created), "created activation choice");
          schedules.push_back(created);
          response->body["revision"] = Value(int64_t{1});
        } else if (request.command == Command::remove) {
          schedules.erase(found);
        } else if (request.command == Command::run) {
          ++runs;
          jobs.emplace_back(Object{{"id", Value(sv::NewId())},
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
          ++cancels;
        }
        receipts[request.request_id] = *response;
        if (lose_reply) {
          lose_reply = false;
          offline = true;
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
        return (actor.elevated_administrator || actor.sid == sid) && (owner.empty() || owner == sid);
      };
      Array rows;
      Object owners;
      for (const auto& schedule : schedules)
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
        for (const auto& value : jobs) {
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
    std::lock_guard<std::mutex> lock(mutex);
    change(*this);
  }

  std::mutex mutex;
  ct::CallerIdentity actor = alice;
  std::string epoch;
  bool offline = false, lose_reply = false;
  Status reject = Status::ok;
  int runs = 0, cancels = 0;
  std::vector<dm::OwnedSchedule> schedules;
  Array jobs;
  std::vector<ct::Request> requests;
  std::map<std::string, ct::Response> receipts;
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
      m_mfcTabCtrl.InsertItem(i, L"fixture");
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
  Check(window.m_mfcListCtrlSchedules.GetItemCount() == 1 && window.m_mfcListCtrlLog.GetItemCount() == 1 &&
            window.m_mfcListCtrlSchedules.GetColumnsCount() == 4 && !window.GetDlgItem(IDC_SERVICE_OWNER_FILTER)->IsWindowVisible(),
        "ordinary hidden views own-only without owner controls");
  window.m_mfcListCtrlSchedules.SetColumnWidth(1, 222);
  Refresh(view);
  Check(window.m_mfcListCtrlSchedules.GetColumnWidth(1) == 222, "refresh preserves manually resized columns");
  Select(window.m_mfcListCtrlSchedules);
  fake.Change([](Fake& server) {
    auto concurrent = server.schedules[0].Save();
    concurrent["identity"].get<Object>()["revision"] = Value(int64_t{2});
    concurrent["definition"].get<Object>()["alias"] = Value(std::string("concurrent edit"));
    Check(dm::OwnedSchedule::Load(concurrent, &server.schedules[0]), "concurrent editor advances authoritative revision");
  });
  view.Edit();
  Wait(view, [&] {
    return view.Current().completion == 1;
  });
  Check(view.HasDraft() && editors == 1 && window.m_mfcListCtrlSchedules.GetItemText(0, 1) != L"edited \u0416 draft",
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
  Check(window.m_mfcListCtrlSchedules.GetItemText(0, 1) == L"edited \u0416 draft",
        "accepted Unicode DTO appears after authoritative refresh");
  fake.Change([&](Fake& server) {
    Check(server.requests.size() == 2 && server.requests[0].body.at("expected_revision").get<int64_t>() == 1 &&
              server.requests.back().body.at("expected_revision").get<int64_t>() == 2 && server.schedules[0].identity().revision == 3 &&
              server.requests.back().body.at("action_ids").get<Array>()[0].get<std::string>() == server.schedules[0].action_ids()[0],
          "draft preserves expected revision and stable action origin");
    server.reject = Status::invalid;
  });
  Select(window.m_mfcListCtrlSchedules);
  view.Edit();
  Wait(view, [&] {
    return view.Current().completion == 3;
  });
  Check(view.HasDraft(), "failed save retains draft");
  view.Discard();
  Check(!view.HasDraft(), "explicit discard releases failed draft");
  Refresh(view);
  Select(window.m_mfcListCtrlSchedules);
  fake.Change([](Fake& server) {
    server.lose_reply = true;
  });
  view.Edit();
  Wait(view, [&] {
    return view.Current().pending;
  });
  Check(view.HasDraft() && !view.Current().snapshot.connected && window.m_mfcListCtrlSchedules.GetItemCount() == 0 &&
            !window.GetDlgItem(IDC_03_BUTTON_RUNNOW)->IsWindowEnabled(),
        "lost save reply clears rows and disables new effects while retaining draft");
  fake.Change([](Fake& server) {
    server.offline = false;
  });
  view.Retry();
  Wait(view, [&] {
    return view.Current().completion == 5;
  });
  Check(!view.HasDraft() && !view.Current().pending, "exact replay acknowledges committed save once");
  fake.Change([](Fake& server) {
    Check(server.requests.size() == 5 && ct::Serialize(server.requests[3]) == ct::Serialize(server.requests[4]),
          "UI retries exact serialized save");
  });
  Refresh(view);
  Select(window.m_mfcListCtrlSchedules);
  view.Run();
  Wait(view, [&] {
    return view.Current().completion == 6;
  });
  Refresh(view);
  Check(window.m_mfcListCtrlActions.GetItemCount() == 1 && window.m_mfcListCtrlActions.GetItemText(0, 4).Find(L"source-file") >= 0,
        "job view renders authorized live file report");
  fake.Change([](Fake& server) {
    server.actor = admin;
  });
  Refresh(view);
  Check(window.m_mfcListCtrlSchedules.GetItemCount() == 2 && window.m_mfcListCtrlSchedules.GetColumnsCount() == 5 &&
            window.m_mfcListCtrlActions.GetColumnsCount() == 6 && window.m_mfcListCtrlLog.GetColumnsCount() == 4 &&
            window.m_mfcListCtrlSchedules.GetItemText(1, 4).Find(StringUtils::FromUtf8(bob.sid).c_str()) >= 0 &&
            window.m_mfcListCtrlSchedules.GetItemText(1, 4).Find(L"fixture-account") >= 0,
        "administrator owner columns span schedules jobs history");
  auto* combo = static_cast<CComboBox*>(window.GetDlgItem(IDC_SERVICE_OWNER_FILTER));
  Check(combo->GetCount() == 3, "administrator owner filter choices");
  combo->SetCurSel(2);
  view.FilterChanged();
  Wait(view, [&] {
    return view.Current().snapshot.owner_filter == bob.sid;
  });
  Check(window.m_mfcListCtrlSchedules.GetItemCount() == 1 && window.m_mfcListCtrlActions.GetItemCount() == 0 &&
            window.m_mfcListCtrlLog.GetItemCount() == 1,
        "owner filter scopes all three lists");
  Select(window.m_mfcListCtrlSchedules);
  fake.Change([](Fake& server) {
    server.reject = Status::conflict;
  });
  view.Edit();
  Wait(view, [&] {
    return view.Current().completion == 7;
  });
  fake.Change([](Fake& server) {
    server.actor = alice;
  });
  Wait(view, [&] {
    return view.Current().identity_generation == 3;
  });
  Check(!view.HasDraft() && window.m_mfcListCtrlSchedules.GetItemCount() <= 1 && combo->GetCount() == 0 &&
            (window.m_mfcListCtrlSchedules.GetItemCount() == 0 || view.Current().snapshot.schedules[0].identity().owner_sid == alice.sid),
        "access downgrade drops draft and foreign rows before new snapshot");
  Refresh(view);
  Check(window.m_mfcListCtrlSchedules.GetItemCount() == 1 && window.m_mfcListCtrlSchedules.GetColumnsCount() == 4,
        "reconnect after downgrade restores only own scope");
  fake.Change([](Fake& server) {
    server.offline = true;
  });
  Wait(view, [&] {
    return !view.Current().snapshot.connected;
  });
  Check(window.m_mfcListCtrlSchedules.GetItemCount() == 0 && window.m_mfcListCtrlActions.GetItemCount() == 0 &&
            window.m_mfcListCtrlLog.GetItemCount() == 0,
        "disconnect clears every list");
  view.Stop();
  fake.Change([](Fake& server) {
    Check(server.runs == 1 && server.cancels == 0, "detaching client does not cancel service work");
  });
  fake.Change([](Fake& server) {
    server.offline = false;
  });
  Window reopened;
  Open(reopened);
  backup::ui::ServiceView second(reopened, fake.Exchange());
  second.Initialize();
  Wait(second, [&] {
    return second.Current().snapshot.connected;
  });
  Check(reopened.m_mfcListCtrlActions.GetItemCount() == 1, "reopening client rediscovers ongoing service job");
  second.Stop();
}

void TestRunAllStopsOnAmbiguity() {
  Fake fake;
  fake.actor = admin;
  Window window;
  Open(window);
  backup::ui::ServiceView view(window, fake.Exchange());
  view.Initialize();
  Wait(view, [&] {
    return view.Current().snapshot.connected;
  });
  fake.Change([](Fake& server) {
    server.lose_reply = true;
  });
  view.RunAll();
  Wait(view, [&] {
    return view.Current().pending;
  });
  fake.Change([](Fake& server) {
    Check(server.runs == 1, "run-all stops remaining owners after ambiguous first acceptance");
    server.offline = false;
  });
  view.Retry();
  Wait(view, [&] {
    return view.Current().completion == 2;
  });
  Refresh(view);
  fake.Change([](Fake& server) {
    Check(server.runs == 1 && server.requests.size() == 2 && ct::Serialize(server.requests[0]) == ct::Serialize(server.requests[1]),
          "reconciling run-all first request never resumes unconfirmed remaining batch");
  });
  view.Stop();
}

void TestRunAllWithUnreadCompletion() {
  Fake fake;
  fake.actor = admin;
  Window window;
  Open(window);
  backup::ui::ServiceView view(window, fake.Exchange());
  view.Initialize();
  Wait(view, [&] {
    return view.Current().snapshot.connected;
  });
  Select(window.m_mfcListCtrlSchedules);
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
    Check(server.runs == 3 && server.requests.size() == 3 && Text(server.requests[0].body, "id") == Text(server.requests[1].body, "id") &&
              Text(server.requests[1].body, "id") != Text(server.requests[2].body, "id"),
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
    Check(server.requests.empty(), "new editor cancel has no service effect");
  });
  accept = true;
  Select(window.m_mfcListCtrlSchedules);
  view.Copy();
  Wait(view, [&] {
    return view.Current().completion == 1;
  });
  Refresh(view);
  Check(!view.HasDraft() && window.m_mfcListCtrlSchedules.GetItemCount() == 2, "copy schedule creates independently owned DTO");
  fake.Change([](Fake& server) {
    Check(server.requests[0].command == Command::create && !server.requests[0].body.count("owner_sid") &&
              server.schedules[2].identity().owner_sid == alice.sid &&
              server.schedules[0].action_ids()[0] != server.schedules[2].action_ids()[0],
          "copied schedule never reuses service identity");
  });
  view.RunAll();
  Wait(view, [&] {
    return view.Current().completion == 3;
  });
  Refresh(view);
  fake.Change([](Fake& server) {
    Check(server.runs == 2 && server.requests[1].command == Command::run && server.requests[2].command == Command::run &&
              Text(server.requests[1].body, "id") != Text(server.requests[2].body, "id"),
          "run all visible submits each selected scope once");
  });
  window.m_mfcTabCtrl.SetCurSel(1);
  view.Edit();
  view.Copy();
  view.New();
  view.Remove();
  Check(!view.HasDraft(), "job tab cannot edit copy create or delete a hidden schedule selection");
  Select(window.m_mfcListCtrlActions);
  view.Run();
  Wait(view, [&] {
    return view.Current().completion == 4;
  });
  Refresh(view);
  fake.Change([](Fake& server) {
    Check(server.cancels == 1 && server.requests.back().command == Command::cancel, "job cancel is an explicit service command");
  });
  window.m_mfcTabCtrl.SetCurSel(0);
  Select(window.m_mfcListCtrlSchedules);
  view.Remove();
  Wait(view, [&] {
    return view.Current().completion == 5;
  });
  Refresh(view);
  fake.Change([](Fake& server) {
    Check(server.requests.back().command == Command::remove && server.requests.back().body.count("expected_revision"),
          "schedule delete carries expected revision");
  });
  Check(window.m_mfcListCtrlSchedules.GetItemCount() == 1, "service deletion appears only through refreshed DTOs");
  view.Stop();
  // Simulate timers pumping a changed authentication mode while the native
  // editor/question is open. Their local copies must outlive cache invalidation.
  for (bool editor : {true, false}) {
    Fake modal;
    modal.actor = admin;
    Window parent;
    Open(parent);
    backup::ui::ServiceView* active = nullptr;
    auto change_identity = [&] {
      modal.Change([](Fake& server) {
        server.actor = alice;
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
    Select(parent.m_mfcListCtrlSchedules, 1);
    if (editor)
      current.Edit();
    else
      current.Remove();
    Check(!current.HasDraft() && current.Current().snapshot.caller.sid == alice.sid,
          "modal owner/access change invalidates old draft safely");
    modal.Change([](Fake& server) {
      Check(server.requests.empty(), "modal identity change cannot submit old save or delete");
    });
    current.Stop();
  }
  Check(Core()->GetLanguage()->ActivateLanguage(L"Russian"), "Russian client language");
  CString owner;
  Core()->GetLanguage()->GetString(0x55, 3, &owner);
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

  int busy_questions = 0;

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
    ++busy_questions;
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
  Select(window.m_mfcListCtrlSchedules);
  window.Client().Run();
  Wait(window.Client(), [&] {
    return window.Client().Current().completion == 1;
  });
  window.Tick();
  Check(window.Exit() && window.busy_questions == 0 && Core()->GetJobs()->GetSize() == jobs,
        "production UI exit neither waits nor prompts for service jobs");
  fake.Change([](Fake& server) {
    Check(server.runs == 1 && server.cancels == 0, "production UI closing preserves service work");
  });
}
}  // namespace

void RunServiceClientTests() {
  checks = 0;
  const BOOL updates = Core()->GetInterfaceSet()->checkForUpdates;
  Core()->GetInterfaceSet()->checkForUpdates = FALSE;

  struct Restore {
    BOOL previous;

    ~Restore() {
      Core()->GetInterfaceSet()->checkForUpdates = previous;
    }
  } restore{updates};

  TestViewsAndDrafts();
  TestRunAllStopsOnAmbiguity();
  TestRunAllWithUnreadCompletion();
  TestCommandsAndModalLifetime();
  TestProductionClientLifecycle();
  std::cout << "service client hidden views drafts replay conflicts owner filters reconnect and detach passed " << checks << " checks\n";
}
