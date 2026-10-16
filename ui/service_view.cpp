#include "stdafx.h"

#include "service_view.h"

#include <set>

#include "../BackUpDlg.h"

namespace backup {
namespace ui {
namespace {
using Object = picojson::object;
using Value = picojson::value;
using Command = contracts::Command;
using Status = contracts::Status;

CString Wide(const std::string& value) {
  return StringUtils::FromUtf8(value).c_str();
}

std::string String(const Object& value, const char* name) {
  return picojson::getString(value, name, "");
}

void Columns(CEListCtrl& list, std::initializer_list<CString> names) {
  list.CtrlSetContainer(nullptr);
  while (list.DeleteColumn(0)) {}
  list.SetExtendedStyle(LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER | LVS_EX_GRIDLINES);
  int index = 0;
  for (const auto& name : names)
    list.InsertColumn(index++, name, LVCFMT_LEFT, 150);
}

void Row(CEListCtrl& list, std::initializer_list<CString> fields) {
  int column = 0, row = list.GetItemCount();
  for (const auto& text : fields) {
    if (!column)
      list.InsertItem(row, text);
    else
      list.SetItemText(row, column, text);
    ++column;
  }
}

int Selected(const CEListCtrl& list) {
  return list.GetNextItem(-1, LVNI_SELECTED);
}

CString Number(int64_t value) {
  return std::to_wstring(value).c_str();
}
}  // namespace

ServiceView::ServiceView(CBackUpDlg& window, client::Exchange exchange, std::function<BOOL(Schedule&)> editor,
                         std::function<bool(const CString&)> question)
    : window_(window), session_(std::move(exchange)),
      editor_(editor ? std::move(editor) : [](Schedule& draft) { return draft.Edit(); }),
      question_(question ? std::move(question) : [](const CString& text) { return Core()->GetLanguage()->Question(text) != FALSE; }) {
}

ServiceView::~ServiceView() {
  Stop();
}

CString ServiceView::Text(WORD id) const {
  CString value;
  Core()->GetLanguage()->GetString(id, &value);
  return value;
}

CString ServiceView::OwnerName(const std::string& sid) const {
  const auto found = view_.snapshot.owners.find(sid);
  if (found != view_.snapshot.owners.end() && found->second.is<Object>()) {
    const auto name = String(found->second.get<Object>(), "display_name");
    if (!name.empty())
      return Wide(name) + L" (" + Wide(sid) + L")";
  }
  return Wide(sid);
}

void ServiceView::Initialize() {
  const CString names[] = {Text(LNG_SERVICE_SCHEDULES), Text(LNG_SERVICE_JOBS), Text(LNG_SERVICE_HISTORY)};
  for (int i = 0; i < 3; ++i) {
    TCITEM item = {};
    item.mask = TCIF_TEXT;
    item.pszText = const_cast<LPWSTR>(names[i].GetString());
    window_.tab_ctrl_.SetItem(i, &item);
  }
  for (UINT id : {UINT(IDC_03_TAB_MAIN), UINT(IDC_03_LIST_SCHEDULES), UINT(IDC_03_LIST_ACTIONS), UINT(IDC_03_LIST_LOG)}) {
    CRect rectangle;
    window_.GetDlgItem(id)->GetWindowRect(rectangle);
    window_.ScreenToClient(rectangle);
    CRect spacing(0, 0, 0, 18);
    window_.MapDialogRect(spacing);
    rectangle.top += spacing.bottom;
    window_.GetDlgItem(id)->MoveWindow(rectangle);
  }
  auto rectangle = [&](int left, int right) {
    CRect value(left, 30, right, 44);
    window_.MapDialogRect(value);
    return value;
  };
  CRect owner_rectangle = rectangle(6, 152);
  owner_rectangle.bottom += 200;
  owners_.Create(WS_CHILD | WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL, owner_rectangle, &window_, IDC_SERVICE_OWNER_FILTER);
  retry_.Create(Text(LNG_SERVICE_RETRY_REQUEST),
                WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
                rectangle(158, 213),
                &window_,
                IDC_SERVICE_RETRY_REQUEST);
  resume_.Create(Text(LNG_SERVICE_RESUME_DRAFT),
                 WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
                 rectangle(215, 278),
                 &window_,
                 IDC_SERVICE_RESUME_DRAFT);
  discard_.Create(Text(LNG_SERVICE_DISCARD_DRAFT),
                  WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
                  rectangle(280, 340),
                  &window_,
                  IDC_SERVICE_DISCARD_DRAFT);
  for (CWnd* control : std::initializer_list<CWnd*>{&owners_, &retry_, &resume_, &discard_})
    control->SetFont(window_.GetFont());
  owners_.SetDroppedWidth(340);
  notice_ = Text(LNG_SERVICE_SERVICE_DISCONNECTED_NO_LOCAL_WORK_WILL_RUN);
  Render();
  session_.Refresh();
  refresh_at_ = GetTickCount64() + 2500;
}

void ServiceView::ClearRows() {
  window_.schedules_list_.DeleteAllItems();
  window_.actions_list_.DeleteAllItems();
  window_.messages_list_.DeleteAllItems();
}

void ServiceView::Render() {
  rendering_ = true;
  // Preserve selection by stable ID while repainting fresh immutable values.
  std::string schedule_id, job_id;
  int selected = Selected(window_.schedules_list_);
  if (selected >= 0)
    schedule_id = StringUtils::ToUtf8(window_.schedules_list_.GetItemText(selected, 0));
  selected = Selected(window_.actions_list_);
  if (selected >= 0)
    job_id = StringUtils::ToUtf8(window_.actions_list_.GetItemText(selected, 0));
  ClearRows();
  const bool admin = view_.snapshot.connected && view_.snapshot.caller.elevated_administrator;
  if (column_language_ != Text(LNG_SERVICE_SCHEDULES) || window_.schedules_list_.GetColumnsCount() != (admin ? 5 : 4)) {
    column_language_ = Text(LNG_SERVICE_SCHEDULES);
    Columns(window_.schedules_list_,
            {Text(LNG_SERVICE_ID), Text(LNG_SERVICE_SCHEDULE), Text(LNG_SERVICE_STATUS), Text(LNG_SERVICE_READINESS_ERROR)});
    Columns(window_.actions_list_,
            {Text(LNG_SERVICE_ID),
             Text(LNG_SERVICE_SCHEDULE),
             Text(LNG_SERVICE_STATUS),
             Text(LNG_SERVICE_ERROR),
             Text(LNG_SERVICE_ACTION_FILE)});
    Columns(window_.messages_list_, {Text(LNG_SERVICE_KIND), Text(LNG_SERVICE_ID), Text(LNG_SERVICE_ERROR)});
    if (admin) {
      window_.schedules_list_.InsertColumn(4, Text(LNG_SERVICE_OWNER), LVCFMT_LEFT, 190);
      window_.actions_list_.InsertColumn(5, Text(LNG_SERVICE_OWNER), LVCFMT_LEFT, 190);
      window_.messages_list_.InsertColumn(3, Text(LNG_SERVICE_OWNER), LVCFMT_LEFT, 190);
    }
  }
  if (view_.snapshot.connected && view_.snapshot.owner_filter == filter_) {
    for (const auto& schedule : view_.snapshot.schedules) {
      CString readiness;
      const auto facts = view_.snapshot.owners.find(schedule.identity().owner_sid);
      if (facts != view_.snapshot.owners.end())
        readiness = Number(picojson::getInt64(facts->second.get<Object>(), "error", 0));
      Row(window_.schedules_list_,
          {Wide(schedule.identity().schedule_id),
           Wide(String(schedule.definition().fields(), "alias")),
           Text(picojson::getBool(schedule.definition().fields(), "active", false) ? LNG_SERVICE_ACTIVE : LNG_SERVICE_INACTIVE),
           readiness});
      const int row = window_.schedules_list_.GetItemCount() - 1;
      if (admin)
        window_.schedules_list_.SetItemText(row, 4, OwnerName(schedule.identity().owner_sid));
      if (schedule_id == schedule.identity().schedule_id)
        window_.schedules_list_.SetItemState(row, LVIS_SELECTED, LVIS_SELECTED);
    }
    for (const auto& value : view_.snapshot.jobs) {
      const auto& job = value.get<Object>();
      const auto& schedule = job.at("schedule").get<Object>();
      domain::OwnedSchedule owned;
      domain::OwnedSchedule::Load(schedule, &owned);
      CString details;
      const auto live = job.find("live");
      if (live != job.end() && live->second.is<Object>()) {
        const auto& progress = live->second.get<Object>();
        details = Number(picojson::getInt64(progress, "index", 0)) + L": " + Wide(String(progress, "source")) + L" -> " +
                  Wide(String(progress, "target"));
      }
      if (!job.at("actions").get<picojson::array>().empty()) {
        const auto& action = job.at("actions").get<picojson::array>().back().get<Object>();
        details = Wide(String(action, "stage")) + L": " + Wide(String(action, "path"));
      }
      Row(window_.actions_list_,
          {Wide(String(job, "id")),
           Wide(String(owned.definition().fields(), "alias")),
           Text(static_cast<WORD>(LNG_SERVICE_RUNNING + picojson::getInt64(job, "status", 0))),
           Number(picojson::getInt64(job, "error", 0)),
           details});
      const int row = window_.actions_list_.GetItemCount() - 1;
      if (admin)
        window_.actions_list_.SetItemText(row, 5, OwnerName(owned.identity().owner_sid));
      if (job_id == String(job, "id"))
        window_.actions_list_.SetItemState(row, LVIS_SELECTED, LVIS_SELECTED);
    }
    for (const auto& value : view_.snapshot.logs) {
      const auto& log = value.get<Object>();
      Row(window_.messages_list_,
          {Wide(String(log, "kind")), Wide(String(log, "subject_id")), Number(picojson::getInt64(log, "error", 0))});
      if (admin)
        window_.messages_list_.SetItemText(window_.messages_list_.GetItemCount() - 1, 3, OwnerName(String(log, "owner_sid")));
    }
  }
  if (!admin) {
    owners_.ShowWindow(SW_HIDE);
    owners_.ResetContent();
    filters_.clear();
  } else {
    // A filtered snapshot may contain only one owner; retain no foreign cache across identity changes.
    std::set<std::string> owners;
    if (!filter_.empty())
      owners.insert(filters_.begin(), filters_.end());
    owners.erase("");
    for (const auto& pair : view_.snapshot.owners)
      owners.insert(pair.first);
    filters_ = {""};
    owners_.ResetContent();
    owners_.AddString(Text(LNG_SERVICE_ALL_OWNERS));
    for (const auto& sid : owners) {
      filters_.push_back(sid);
      owners_.AddString(OwnerName(sid));
    }
    int index = 0;
    for (size_t i = 0; i < filters_.size(); ++i)
      if (filters_[i] == filter_)
        index = static_cast<int>(i);
    owners_.SetCurSel(index);
    owners_.ShowWindow(SW_SHOW);
  }
  rendering_ = false;
  UpdateControls();
}

void ServiceView::Tick() {
  if (stopped_)
    return;
  auto current = session_.State();
  if (current.serial != serial_) {
    current = session_.Read();
    serial_ = current.serial;
    if (generation_ && generation_ != current.identity_generation) {
      draft_.reset();
      origin_.reset();
      submitting_draft_ = false;
      run_all_.clear();
      run_all_in_flight_ = false;
      filter_.clear();
      filters_.clear();
      notice_ = Text(LNG_SERVICE_IDENTITY_OR_ACCESS_CHANGED_PREVIOUS_DRAFTS_WERE_DISCARDED);
    }
    generation_ = current.identity_generation;
    if (current.completion != completion_) {
      completion_ = current.completion;
      if (current.pending)
        notice_ = Text(LNG_SERVICE_OUTCOME_UNCERTAIN_RETRY_THE_SAME_REQUEST_TO_RECONCILE);
      else if (current.status == Status::ok) {
        notice_ = Text(LNG_SERVICE_REQUEST_ACCEPTED_BY_SERVICE);
        if (submitting_draft_) {
          draft_.reset();
          origin_.reset();
          submitting_draft_ = false;
          conflict_ = false;
        }
      } else {
        conflict_ = current.status == Status::conflict;
        notice_ = Text(conflict_ ? LNG_SERVICE_REVISION_CONFLICT_DRAFT_RETAINED_REFRESH_THEN_RESUME_TO_RECONCILE
                                 : (current.status == Status::request_expired
                                        ? LNG_SERVICE_REQUEST_EXPIRED_INSPECT_CURRENT_SERVICE_STATE_BEFORE_SUBMITTING_AGAIN
                                        : LNG_SERVICE_REQUEST_FAILED_DRAFT_RETAINED));
        submitting_draft_ = false;
      }
      refresh_at_ = 0;
      if (!run_all_.empty() && run_all_in_flight_) {
        run_all_in_flight_ = false;
        if (current.pending || current.status != Status::ok)
          run_all_.clear();
        else
          run_all_.pop_front();
      }
    }
    if (current.snapshot.connected && notice_ == Text(LNG_SERVICE_SERVICE_DISCONNECTED_NO_LOCAL_WORK_WILL_RUN))
      notice_.Empty();
    view_ = std::move(current);
    if (!view_.snapshot.connected)
      filters_.clear();
    Render();
  }
  if (!current.busy && !run_all_.empty() && !current.pending && !run_all_in_flight_) {
    run_all_in_flight_ = session_.Submit(Command::run, {{"id", Value(run_all_.front())}});
    if (!run_all_in_flight_)
      run_all_.clear();
  } else if (!current.busy && GetTickCount64() >= refresh_at_) {
    if (session_.Refresh(filter_))
      refresh_at_ = GetTickCount64() + 2500;
  }
  UpdateControls();
}

const domain::OwnedSchedule* ServiceView::SelectedSchedule() const {
  const int row = Selected(window_.schedules_list_);
  if (!view_.snapshot.connected || row < 0 || static_cast<size_t>(row) >= view_.snapshot.schedules.size() ||
      view_.snapshot.owner_filter != filter_)
    return nullptr;
  return &view_.snapshot.schedules[row];
}

const Object* ServiceView::SelectedJob() const {
  const int row = Selected(window_.actions_list_);
  if (!view_.snapshot.connected || row < 0 || static_cast<size_t>(row) >= view_.snapshot.jobs.size() ||
      view_.snapshot.owner_filter != filter_)
    return nullptr;
  return &view_.snapshot.jobs[row].get<Object>();
}

void ServiceView::UpdateControls() {
  const auto state = session_.State();
  const bool enabled = state.snapshot.connected && !state.busy && !state.pending && run_all_.empty() &&
                       state.snapshot.owner_filter == filter_ && state.identity_generation == generation_;
  const int tab = window_.tab_ctrl_.GetCurSel();
  window_.GetDlgItem(IDC_03_BUTTON_NEW)->EnableWindow(enabled && tab == 0 && !draft_);
  window_.GetDlgItem(IDC_03_BUTTON_EDIT)->EnableWindow(enabled && tab == 0 && SelectedSchedule() && !draft_);
  window_.GetDlgItem(IDC_03_BUTTON_DELETE)->EnableWindow(enabled && tab == 0 && SelectedSchedule());
  window_.GetDlgItem(IDC_03_BUTTON_RUNNOW)->SetWindowText(tab == 1 ? Text(LNG_SERVICE_CANCEL_JOB) : Text(LNG_SERVICE_RUN_NOW));
  const auto* job = SelectedJob();
  const auto* selected_schedule = SelectedSchedule();
  window_.GetDlgItem(IDC_03_BUTTON_RUNNOW)
      ->EnableWindow(
          enabled &&
          ((tab == 0 && selected_schedule && picojson::getBool(selected_schedule->definition().fields(), "active", true)) ||
           (tab == 1 && job && picojson::getInt64(*job, "status", 4) == 0 && !picojson::getBool(*job, "cancel_requested", false))));
  retry_.EnableWindow(!state.busy && state.pending);
  resume_.EnableWindow(!state.busy && !state.pending && draft_ != nullptr);
  discard_.EnableWindow(!state.busy && !state.pending && draft_ != nullptr);
  owners_.EnableWindow(!state.busy && !state.pending && !draft_);
  CString status =
      !state.snapshot.connected ? Text(LNG_SERVICE_SERVICE_DISCONNECTED_NO_LOCAL_WORK_WILL_RUN) : Text(LNG_SERVICE_CONNECTED_TO_SERVICE);
  if (!notice_.IsEmpty())
    status += L" " + notice_;
  if (state.error)
    status += L" (" + Number(state.error) + L")";
  window_.SetDlgItemText(IDC_03_STATIC_STATUS, status);
}

void ServiceView::Selection() {
  if (!rendering_)
    UpdateControls();
}

void ServiceView::New() {
  if (window_.tab_ctrl_.GetCurSel() != 0)
    return;
  if (draft_ || !view_.snapshot.connected || session_.State().busy || session_.State().pending)
    return;
  origin_.reset();
  draft_ = std::make_unique<Schedule>();
  draft_->SetActive(FALSE);
  if (EditDraft())
    SaveDraft();
  else {
    draft_.reset();
    origin_.reset();
  }
  UpdateControls();
}

void ServiceView::Edit() {
  if (window_.tab_ctrl_.GetCurSel() != 0)
    return;
  const auto* schedule = SelectedSchedule();
  if (!schedule || draft_ || session_.State().busy || session_.State().pending)
    return;
  origin_ = *schedule;
  draft_ = std::make_unique<Schedule>();
  auto json = schedule->definition().Save();
  if (!draft_->Load(json)) {
    draft_.reset();
    origin_.reset();
    return;
  }
  for (size_t i = 0; i < schedule->action_ids().size(); ++i)
    draft_->GetActions()->GetEntry(static_cast<int>(i))->service_action_id_ = schedule->action_ids()[i];
  if (EditDraft())
    SaveDraft();
  else {
    draft_.reset();
    origin_.reset();
  }
  UpdateControls();
}

bool ServiceView::EditDraft() {
  if (!draft_)
    return false;
  const auto generation = generation_;
  Schedule local(*draft_);
  const bool accepted = editor_(local) != FALSE;
  // Modal editors pump timers: identity changes may have discarded the stored
  // draft while this independently owned local copy remained open.
  if (!accepted || generation != generation_ || !draft_)
    return false;
  *draft_ = local;
  return true;
}

void ServiceView::SaveDraft() {
  Object definition{{"type", Value(static_cast<int64_t>(domain::Kind::schedule))}};
  domain::Definition checked;
  if (!draft_ || !draft_->Save(definition) || !domain::Definition::Load(definition, &checked)) {
    notice_ = Text(LNG_SERVICE_REQUEST_FAILED_DRAFT_RETAINED);
    return;
  }
  Object body{{"definition", Value(definition)}};
  Command command = Command::create;
  if (origin_) {
    command = Command::update;
    body["id"] = Value(origin_->identity().schedule_id);
    body["expected_revision"] = Value(static_cast<int64_t>(origin_->identity().revision));
    picojson::array ids;
    std::set<std::string> origins;
    for (int i = 0; i < draft_->GetActions()->GetEntriesCount(); ++i) {
      const auto id = draft_->GetActions()->GetEntry(i)->service_action_id_;
      const bool valid = std::find(origin_->action_ids().begin(), origin_->action_ids().end(), id) != origin_->action_ids().end() &&
                         origins.insert(id).second;
      ids.emplace_back(valid ? id : "");
    }
    body["action_ids"] = Value(ids);
  }
  submitting_draft_ = session_.Submit(command, std::move(body));
  notice_ = Text(submitting_draft_ ? LNG_SERVICE_DRAFT_AWAITING_SERVICE_ACCEPTANCE : LNG_SERVICE_REQUEST_FAILED_DRAFT_RETAINED);
}

void ServiceView::Remove() {
  if (window_.tab_ctrl_.GetCurSel() != 0)
    return;
  const auto* selected = SelectedSchedule();
  if (!selected)
    return;
  const auto schedule = *selected;
  const auto generation = generation_;
  if (!question_(Text(LNG_SERVICE_DELETE_THIS_SCHEDULE_FROM_THE_SERVICE)) || generation != generation_)
    return;
  session_.Submit(
      Command::remove,
      {{"id", Value(schedule.identity().schedule_id)}, {"expected_revision", Value(static_cast<int64_t>(schedule.identity().revision))}});
}

void ServiceView::Run() {
  if (window_.tab_ctrl_.GetCurSel() == 0) {
    if (const auto* schedule = SelectedSchedule())
      session_.Submit(Command::run, {{"id", Value(schedule->identity().schedule_id)}});
  } else if (window_.tab_ctrl_.GetCurSel() == 1) {
    if (const auto* job = SelectedJob())
      session_.Submit(Command::cancel, {{"id", job->at("id")}});
  }
}

void ServiceView::Copy() {
  if (window_.tab_ctrl_.GetCurSel() != 0)
    return;
  const auto* selected = SelectedSchedule();
  if (!selected || draft_ || Busy() || session_.State().pending)
    return;
  auto definition = selected->definition().Save();
  draft_ = std::make_unique<Schedule>();
  origin_.reset();
  if (!draft_->Load(definition)) {
    draft_.reset();
    return;
  }
  CString prefix;
  Core()->GetLanguage()->GetString(LNG_MESSAGE_COPY_OF, &prefix);
  draft_->SetAlias(prefix + L" " + draft_->GetAlias());
  if (EditDraft())
    SaveDraft();
  else
    draft_.reset();
  UpdateControls();
}

void ServiceView::RunAll() {
  if (!view_.snapshot.connected || draft_ || Busy() || session_.State().pending || !run_all_.empty())
    return;
  for (const auto& schedule : view_.snapshot.schedules)
    if (picojson::getBool(schedule.definition().fields(), "active", true))
      run_all_.push_back(schedule.identity().schedule_id);
  Tick();
}

void ServiceView::ContextMenu() {
  CMenu menu;
  menu.CreatePopupMenu();
  const int tab = window_.tab_ctrl_.GetCurSel();
  const auto state = session_.State();
  if (!state.snapshot.connected || state.busy || state.pending || !run_all_.empty())
    return;
  if (tab == 0) {
    const bool selected = SelectedSchedule() != nullptr;
    menu.AppendMenu(MF_STRING | (draft_ ? MF_GRAYED : 0), ID_SERVICE_NEW_SCHEDULE, Text(LNG_SERVICE_NEW_SCHEDULE));
    menu.AppendMenu(MF_STRING | (!selected || draft_ ? MF_GRAYED : 0), ID_SERVICE_COPY_SCHEDULE, Text(LNG_SERVICE_COPY_SCHEDULE));
    menu.AppendMenu(MF_STRING | (!selected || draft_ ? MF_GRAYED : 0), ID_SERVICE_EDIT_SCHEDULE, Text(LNG_SERVICE_EDIT_SCHEDULE));
    menu.AppendMenu(MF_STRING | (!selected ? MF_GRAYED : 0), ID_SERVICE_DELETE_SCHEDULE, Text(LNG_SERVICE_DELETE_SCHEDULE));
    menu.AppendMenu(MF_STRING | (!selected ? MF_GRAYED : 0), ID_SERVICE_RUN_SCHEDULE, Text(LNG_SERVICE_RUN_NOW));
    menu.AppendMenu(MF_STRING | (draft_ ? MF_GRAYED : 0), ID_SERVICE_RUN_VISIBLE_SCHEDULES, Text(LNG_SERVICE_RUN_ALL_VISIBLE_SCHEDULES));
  } else if (tab == 1 && SelectedJob())
    menu.AppendMenu(MF_STRING, ID_SERVICE_CANCEL_JOB, Text(LNG_SERVICE_CANCEL_JOB));
  else
    return;
  const auto generation = generation_;
  POINT point;
  GetCursorPos(&point);
  const auto command = menu.TrackPopupMenu(TPM_RETURNCMD | TPM_LEFTALIGN, point.x, point.y, &window_);
  if (generation != generation_)
    return;
  switch (command) {
    case ID_SERVICE_NEW_SCHEDULE:
      New();
      break;
    case ID_SERVICE_COPY_SCHEDULE:
      Copy();
      break;
    case ID_SERVICE_EDIT_SCHEDULE:
      Edit();
      break;
    case ID_SERVICE_DELETE_SCHEDULE:
      Remove();
      break;
    case ID_SERVICE_RUN_SCHEDULE:
      Run();
      break;
    case ID_SERVICE_RUN_VISIBLE_SCHEDULES:
      RunAll();
      break;
    case ID_SERVICE_CANCEL_JOB:
      Run();
      break;
  }
}

void ServiceView::Retry() {
  session_.Retry();
  UpdateControls();
}

void ServiceView::Resume() {
  if (!draft_ || session_.State().busy || session_.State().pending)
    return;
  if (conflict_ && origin_) {
    const auto found = std::find_if(view_.snapshot.schedules.begin(), view_.snapshot.schedules.end(), [&](const auto& schedule) {
      return schedule.identity().schedule_id == origin_->identity().schedule_id &&
             schedule.identity().owner_sid == origin_->identity().owner_sid;
    });
    if (found == view_.snapshot.schedules.end())
      return;
    const auto reconciled = *found;
    const auto generation = generation_;
    if (!question_(Text(LNG_SERVICE_REBASE_THIS_RETAINED_DRAFT_ONTO_THE_DISPLAYED_REVISION_REVIEW)) || generation != generation_ || !draft_)
      return;
    origin_ = reconciled;
    conflict_ = false;
  }
  if (EditDraft())
    SaveDraft();
  UpdateControls();
}

void ServiceView::Discard() {
  if (!session_.State().busy && !session_.State().pending && draft_ && question_(Text(LNG_SERVICE_DISCARD_THE_UNSAVED_DRAFT))) {
    draft_.reset();
    origin_.reset();
    conflict_ = false;
    notice_.Empty();
  }
  UpdateControls();
}

void ServiceView::FilterChanged() {
  if (rendering_ || draft_ || session_.State().busy || session_.State().pending)
    return;
  const int index = owners_.GetCurSel();
  if (index < 0 || static_cast<size_t>(index) >= filters_.size())
    return;
  filter_ = filters_[index];
  ClearRows();
  refresh_at_ = 0;
  Tick();
}

void ServiceView::Stop() {
  if (!stopped_) {
    stopped_ = true;
    session_.Stop();
  }
}
}  // namespace ui
}  // namespace backup
