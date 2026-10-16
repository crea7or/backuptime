#include "stdafx.h"

#include "scheduling_tests.h"

#include <atomic>
#include <functional>
#include <iostream>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include "action_7zip.h"
#include "action_copy.h"
#include "action_delete.h"
#include "action_pause.h"
#include "action_sync.h"
#include "domain_adapter_tests.h"
#include "folder_custom.h"
#include "job.h"
#include "jobs_container.h"
#include "schedules_container.h"
#include "ui/native_reporting.h"

namespace {
const char* group = "schedule model";
size_t scenarios = 0;

void Require(bool condition, const char* message) {
  if (!condition)
    throw std::runtime_error(std::string("scheduling test [") + group + "]: " + message);
}

void Scenario() {
  ++scenarios;
}

CompactTime FixedTime() {
  CompactTime time(0);
  Require(time.SetFromMinutes(36543675), "fixed UTC time fixture");
  return time;
}

FILETIME BackupTime(DWORD seconds) {
  const uint64_t ticks = 132000000000000000ULL + uint64_t(seconds) * 10000000;
  const FILETIME time = {static_cast<DWORD>(ticks), static_cast<DWORD>(ticks >> 32)};
  return time;
}

bool SameTime(const FILETIME& left, const FILETIME& right) {
  return CompareFileTime(&left, &right) == 0;
}

picojson::object Object(Entry* entry) {
  picojson::object object;
  Require(entry->Save(object), "entry save");
  return object;
}

std::string Saved(Entry* entry) {
  return picojson::value(Object(entry)).serialize();
}

std::string Saved(SchedulesContainer* schedules) {
  picojson::object object;
  Require(schedules->Save(object, "schedules"), "schedule container save");
  return picojson::value(object).serialize();
}

EventResult DeviceContext() {
  EventResult result;
  result.type = TYPE_EVENT_DEVICE;
  result.time = FixedTime();
  result.event_name = L"device \u0416";
  result.event_data = L"X:\\";
  return result;
}

bool SameResult(const EventResult& left, const EventResult& right) {
  return left.type == right.type && left.time == right.time && left.event_name == right.event_name && left.event_data == right.event_data;
}

class ControlledSchedule : public Schedule {
 public:

  enum class Submission { accept, reject, fail };
  Submission submission_ = Submission::accept;
  int submissions_ = 0;
  std::unique_ptr<Job> accepted_;
  std::function<INT_PTR(Schedule*)> edit_;
  std::shared_ptr<bool> destroyed_;

  ~ControlledSchedule() override {
    if (destroyed_)
      *destroyed_ = true;
  }

  void SetContext(const EventResult& value) {
    trigger_result_ = value;
  }

  void SetActivation(const CompactTime& value) {
    last_activation_time_ = value;
  }

 protected:

  BOOL SubmitJob() override {
    ++submissions_;
    if (submission_ == Submission::fail)
      throw std::runtime_error("injected submission failure");
    if (submission_ == Submission::reject)
      return FALSE;
    accepted_ = std::make_unique<Job>();
    accepted_->SetSchedule(this);
    return TRUE;
  }

  INT_PTR RunEditor(Schedule* draft) override {
    return edit_ ? edit_(draft) : IDCANCEL;
  }
};

EventTime* AddTimer(Schedule* schedule) {
  auto timer = std::make_unique<EventTime>();
  timer->SetAlias(L"timer \u0416");
  timer->SetActivationTime(FixedTime());
  timer->SetLastActivationTime(CompactTime(0));
  auto* pointer = timer.get();
  schedule->GetEvents()->AddEntry(timer.release());
  return pointer;
}

EventData Tick() {
  EventData tick;
  tick.type = TYPE_EVENT_TIME;
  tick.time = FixedTime();
  return tick;
}

void AddModel(Schedule* schedule) {
  schedule->SetAlias(L"schedule \u0414\u0430\u043d\u043d\u044b\u0435 \u4f60\u597d");
  schedule->SetInfo(L"last run \u0416");
  schedule->SetDeleteAfterEvent(TRUE);
  auto pause = std::make_unique<ActionPause>();
  pause->SetAlias(L"first action");
  pause->SetPause(0);
  pause->SetListItem(11);
  schedule->GetActions()->AddEntry(pause.release());
  auto copy = std::make_unique<ActionCopy>();
  copy->SetAlias(L"second action");
  auto folder = std::make_unique<FilesFolder>();
  folder->SetAlias(L"model source");
  auto filter = std::make_unique<Filter>();
  filter->SetAlias(L"*.txt");
  folder->GetFilters()->AddEntry(filter.release());
  copy->GetSourceFolders()->AddEntry(folder.release());
  schedule->GetActions()->AddEntry(copy.release());
  AddTimer(schedule)->SetLastActivationTime(FixedTime());
  auto device = std::make_unique<EventDevice>();
  device->SetAlias(L"second event");
  device->SetStateFilter(DeviceState::DISCONNECTED, TRUE);
  schedule->GetEvents()->AddEntry(device.release());
}

void TestScheduleModel() {
  Scenario();
  SchedulesContainer factory;
  std::unique_ptr<Entry> entry(factory.GetNew(TYPE_SCHEDULE));
  auto* schedule = dynamic_cast<Schedule*>(entry.get());
  Require(schedule && schedule->IsActive() && !schedule->IsDeleteAfterEvent() && schedule->GetType() == TYPE_SCHEDULE &&
              schedule->GetListItem() == -1 && schedule->GetActions()->GetEntriesCount() == 0 &&
              schedule->GetEvents()->GetEntriesCount() == 0 && schedule->GetEventResult().type == TYPE_NULL &&
              schedule->GetImage() == ICON_SCHEDULE,
          "factory/default state");
  for (const auto type : {TYPE_NULL, TYPE_EVENT_TIME, TYPE_ACTION_PAUSE})
    Require(factory.GetNew(type) == nullptr, "schedule factory accepted foreign type");
  AddModel(schedule);
  schedule->SetListItem(42);
  const auto before = Saved(schedule);

  Scenario();
  std::unique_ptr<Entry> clone(schedule->GetNewCopy());
  auto* copied = dynamic_cast<Schedule*>(clone.get());
  Require(copied && copied != schedule && copied->GetListItem() == -1 && Saved(copied) == before &&
              copied->GetActions()->GetEntry(0)->GetListItem() == -1,
          "schedule clone configuration/UI observers");
  copied->SetAlias(L"changed clone");
  copied->GetActions()->GetEntry(0)->SetAlias(L"changed action");
  auto* copy = dynamic_cast<ActionCopy*>(copied->GetActions()->GetEntry(1));
  auto* folder = dynamic_cast<FilesFolder*>(copy->GetSourceFolders()->GetEntry(0));
  folder->SetAlias(L"changed folder");
  folder->GetFilters()->GetEntry(0)->SetAlias(L"changed filter");
  dynamic_cast<EventTime*>(copied->GetEvents()->GetEntry(0))->SetPeriodicityValue(99);
  copied->GetEvents()->DeleteEntry(copied->GetEvents()->GetEntry(1));
  Require(Saved(schedule) == before, "clone shared nested model ownership");

  Scenario();
  auto object = Object(schedule);
  Schedule loaded;
  Require(loaded.Load(object) && Saved(&loaded) == before && loaded.GetActions()->GetEntry(0)->GetType() == TYPE_ACTION_PAUSE &&
              loaded.GetActions()->GetEntry(1)->GetType() == TYPE_ACTION_COPY &&
              loaded.GetEvents()->GetEntry(0)->GetType() == TYPE_EVENT_TIME &&
              loaded.GetEvents()->GetEntry(1)->GetType() == TYPE_EVENT_DEVICE,
          "Unicode/options/ordered children JSON round trip");
  Scenario();
  const wchar_t* expected[] = {schedule->GetAlias(), L"first action, second action", L"timer \u0416, second event", schedule->GetInfo()};
  for (int column = 0; column < 4; ++column) {
    LVITEM item = {};
    item.mask = LVIF_TEXT | LVIF_IMAGE;
    item.iSubItem = column;
    schedule->GetListDispInfo(&item);
    Require(item.pszText && std::wstring(item.pszText) == expected[column] && item.iImage == ICON_SCHEDULE, "list column/image mapping");
  }
  schedule->SetActive(FALSE);
  Require(schedule->GetImage() == ICON_SCHEDULE_GRAY, "inactive image mapping");

  SchedulesContainer stored;
  stored.AddEntry(schedule->GetNewCopy());
  const auto unchanged = Saved(&stored);
  picojson::object container;
  stored.Save(container, "schedules");
  for (int fault = 0; fault < 7; ++fault) {
    Scenario();
    auto malformed = container;
    auto& candidate = malformed["schedules"].get<picojson::array>()[0].get<picojson::object>();
    if (fault == 0)
      candidate["active"] = picojson::value(std::string("bad"));
    else if (fault == 1)
      candidate["delete_after_event"] = picojson::value(int64_t(1));
    else if (fault == 2)
      candidate.erase("actions");
    else if (fault == 3)
      candidate["events"] = picojson::value(int64_t(0));
    else if (fault == 4)
      candidate["actions"].get<picojson::array>()[1].get<picojson::object>()["type"] = picojson::value(int64_t(TYPE_EVENT_TIME));
    else if (fault == 5)
      candidate["events"].get<picojson::array>()[0].get<picojson::object>()["periodicity_selected"] = picojson::value(int64_t(99));
    else
      candidate["last_activation_time"] = picojson::value(int64_t(-1));
    Require(!stored.Load(malformed, "schedules") && Saved(&stored) == unchanged, "malformed load replaced live schedules");
  }
}

void TestSubmission() {
  group = "submission";
  ControlledSchedule schedule;
  schedule.SetActivation(CompactTime(0));
  schedule.SetAlias(L"accepted \u0416");
  auto* timer = AddTimer(&schedule);
  const auto baseline = Saved(&schedule);
  Scenario();
  schedule.SetActive(FALSE);
  Require(!schedule.StartActions() && !schedule.Check(Tick()) && schedule.submissions_ == 0 && timer->GetLastActivationTime().IsEmpty(),
          "inactive schedule submitted or consumed event");
  schedule.SetActive(TRUE);
  Scenario();
  auto unrelated = Tick();
  unrelated.type = TYPE_EVENT_DEVICE;
  Require(!schedule.Check(unrelated) && schedule.submissions_ == 0 && Saved(&schedule) == baseline, "nonmatching event submitted");
  Scenario();
  schedule.submission_ = ControlledSchedule::Submission::reject;
  Require(!schedule.Check(Tick()) && schedule.submissions_ == 1 && Saved(&schedule) == baseline &&
              schedule.GetEventResult().type == TYPE_NULL && !schedule.accepted_,
          "rejected submission changed activation/info/context");
  Scenario();
  schedule.submission_ = ControlledSchedule::Submission::fail;
  bool threw = false;
  try {
    schedule.Check(Tick());
  } catch (const std::runtime_error&) {
    threw = true;
  }
  Require(threw && Saved(&schedule) == baseline && timer->GetLastActivationTime().IsEmpty() && schedule.GetEventResult().type == TYPE_NULL,
          "throwing submission failed to restore event state");
  Scenario();
  schedule.submission_ = ControlledSchedule::Submission::accept;
  Require(schedule.Check(Tick()) && schedule.accepted_ && timer->GetLastActivationTime() == FixedTime() &&
              SameResult(schedule.GetEventResult(), *schedule.accepted_->GetEventResult()) &&
              picojson::getInt64(Object(&schedule), "last_activation_time", 0) == static_cast<int64_t>(FixedTime().GetInMinutes()) &&
              *schedule.GetInfo(),
          "accepted retry lost activation/context/info");
  const int calls = schedule.submissions_;
  Scenario();
  Require(!schedule.Check(Tick()) && schedule.submissions_ == calls && schedule.GetEventResult().type == TYPE_NULL,
          "accepted one-shot triggered twice or retained stale context");
  Scenario();
  ControlledSchedule manual;
  manual.SetContext(DeviceContext());
  Require(manual.StartActions() && manual.submissions_ == 1 && SameResult(*manual.accepted_->GetEventResult(), DeviceContext()),
          "manual execution required an event or lost supplied context");
}

void TestOneShotRemoval() {
  group = "one-shot ownership";
  SchedulesContainer schedules;
  std::vector<std::shared_ptr<bool>> destroyed;
  std::vector<ControlledSchedule*> observers;
  std::vector<std::unique_ptr<Job>> snapshots;
  for (int index = 0; index < 5; ++index) {
    auto schedule = std::make_unique<ControlledSchedule>();
    schedule->destroyed_ = std::make_shared<bool>(false);
    destroyed.push_back(schedule->destroyed_);
    schedule->SetAlias((L"schedule " + std::to_wstring(index)).c_str());
    schedule->SetDeleteAfterEvent(index != 3);
    schedule->SetActive(index != 4);
    if (index == 1)
      schedule->submission_ = ControlledSchedule::Submission::reject;
    AddTimer(schedule.get());
    auto action = std::make_unique<ActionPause>();
    action->SetPause(0);
    action->SetAlias(L"retained action");
    schedule->GetActions()->AddEntry(action.release());
    observers.push_back(schedule.get());
    schedules.AddEntry(schedule.release());
  }
  int detached = 0;
  const auto detach = [&](Schedule* schedule) {
    auto* controlled = static_cast<ControlledSchedule*>(schedule);
    Require(!*controlled->destroyed_ && schedules.SearchBy(schedule) >= 0 && controlled->accepted_ &&
                controlled->accepted_->GetEventResult()->time == FixedTime(),
            "one-shot owner released before observer detachment/snapshot");
    snapshots.push_back(std::move(controlled->accepted_));
    ++detached;
  };
  Scenario();
  Require(schedules.Check(Tick(), detach) && detached == 2 && schedules.GetEntriesCount() == 3 && *destroyed[0] && *destroyed[2] &&
              !*destroyed[1] && !*destroyed[3] && !*destroyed[4] && observers[3]->submissions_ == 1 && observers[4]->submissions_ == 0,
          "deletion skipped neighbor, removed rejected/repeated/inactive schedule or reported wrong change");
  Scenario();
  Require(snapshots.size() == 2 && std::wstring(snapshots[0]->GetScheduleName()) == L"schedule 0" &&
              std::wstring(snapshots[1]->GetScheduleName()) == L"schedule 2" && snapshots[0]->GetActions()->GetEntriesCount() == 1 &&
              snapshots[1]->GetEventResult()->time == FixedTime(),
          "accepted job snapshots did not survive one-shot owner destruction");
  Scenario();
  observers[1]->submission_ = ControlledSchedule::Submission::accept;
  Require(schedules.Check(Tick(), detach) && detached == 3 && *destroyed[1] && schedules.GetEntriesCount() == 2,
          "one-shot rejected retry not retained/deleted correctly");
  Scenario();
  Require(!schedules.Check(Tick(), detach) && detached == 3 && schedules.GetEntriesCount() == 2, "no deletion reported changed");
  Scenario();
  SchedulesContainer no_observers;
  auto schedule = std::make_unique<ControlledSchedule>();
  schedule->SetDeleteAfterEvent(TRUE);
  AddTimer(schedule.get());
  no_observers.AddEntry(schedule.release());
  Require(no_observers.Check(Tick()) && no_observers.GetEntriesCount() == 0, "one-shot deletion required an observer callback");
}

void TestEditor() {
  group = "editor";
  for (const auto result : {INT_PTR(IDCANCEL), INT_PTR(IDOK), INT_PTR(-1)}) {
    Scenario();
    ControlledSchedule schedule;
    AddModel(&schedule);
    const auto before = Saved(&schedule);
    schedule.edit_ = [&](Schedule* draft) {
      Require(draft != &schedule && draft->GetActions()->GetEntry(0) != schedule.GetActions()->GetEntry(0),
              "editor did not receive deep draft");
      draft->SetAlias(L"edited schedule");
      draft->SetActive(FALSE);
      draft->SetDeleteAfterEvent(FALSE);
      draft->GetActions()->DeleteAll();
      draft->GetEvents()->DeleteAll();
      Require(Saved(&schedule) == before, "editing draft changed live model before acceptance");
      return result;
    };
    Require((schedule.Edit() != FALSE) == (result == IDOK), "editor return decision");
    if (result == IDOK)
      Require(std::wstring(schedule.GetAlias()) == L"edited schedule" && !schedule.IsActive() && !schedule.IsDeleteAfterEvent() &&
                  schedule.GetActions()->GetEntriesCount() == 0 && schedule.GetEvents()->GetEntriesCount() == 0,
              "accepted draft not published");
    else
      Require(Saved(&schedule) == before, "cancelled/failed editor changed schedule");
  }
  Scenario();
  ControlledSchedule exceptional;
  AddModel(&exceptional);
  const auto before = Saved(&exceptional);
  exceptional.edit_ = [](Schedule* draft) -> INT_PTR {
    draft->GetActions()->DeleteAll();
    throw std::runtime_error("injected editor failure");
  };
  bool threw = false;
  try {
    exceptional.Edit();
  } catch (const std::runtime_error&) {
    threw = true;
  }
  Require(threw && Saved(&exceptional) == before, "throwing editor changed live model");

  Scenario();
  ControlledSchedule live;
  auto action = std::make_unique<ActionCopy>();
  action->SetAlias(L"original copy");
  auto baseline = BackupTime(0);
  action->SetTimeOfLastBackup(&baseline);
  live.GetActions()->AddEntry(action.release());
  Job worker;
  worker.SetSchedule(&live);
  auto* snapshot = dynamic_cast<const ActionCopy*>(worker.GetActions()->GetEntry(0));
  auto complete = BackupTime(1);
  live.edit_ = [&](Schedule* draft) {
    draft->GetActions()->GetEntry(0)->SetAlias(L"edited copy");
    const_cast<ActionCopy*>(snapshot)->UpdateValues(&complete);
    return IDOK;
  };
  Require(live.Edit(), "live progress edit acceptance");
  auto* surviving = dynamic_cast<ActionCopy*>(live.GetActions()->GetEntry(0));
  Require(SameTime(surviving->GetTimeOfLastBackup(), complete), "editor overwrote completion during draft editing");
  complete = BackupTime(2);
  const_cast<ActionCopy*>(snapshot)->UpdateValues(&complete);
  Require(SameTime(surviving->GetTimeOfLastBackup(), complete), "accepted edit detached existing worker publication");
  Scenario();
  live.edit_ = [&](Schedule* draft) {
    draft->GetActions()->GetEntry(0)->SetAlias(L"discarded name");
    complete = BackupTime(3);
    const_cast<ActionCopy*>(snapshot)->UpdateValues(&complete);
    return IDCANCEL;
  };
  Require(!live.Edit() && std::wstring(surviving->GetAlias()) == L"edited copy" && SameTime(surviving->GetTimeOfLastBackup(), complete),
          "cancelled edit lost live progress or published draft options");
  Scenario();
  live.edit_ = [](Schedule* draft) {
    draft->GetActions()->DeleteAll();
    draft->GetActions()->AddEntry(new ActionCopy);
    return IDOK;
  };
  Require(live.Edit(), "replacement action edit");
  complete = BackupTime(4);
  const_cast<ActionCopy*>(snapshot)->UpdateValues(&complete);
  auto* replacement = dynamic_cast<ActionCopy*>(live.GetActions()->GetEntry(0));
  Require(SameTime(replacement->GetTimeOfLastBackup(), FILETIME{}), "removed action worker published into unrelated replacement");
}

struct Trace {
  std::vector<int> order;
  const Job* observed_job = nullptr;
  std::atomic<int> destroyed_copies{0};
  std::atomic<int> deleted_exceptions{0};
};

class CountedException : public CException {
 public:

  explicit CountedException(std::shared_ptr<Trace> trace) : CException(TRUE), trace_(std::move(trace)) {
  }

  ~CountedException() override {
    ++trace_->deleted_exceptions;
  }

 private:

  std::shared_ptr<Trace> trace_;
};

class ProbeAction : public ActionPause {
 public:

  enum class Result { success, failure, cancel, standard_exception, mfc_exception };

  ProbeAction(std::shared_ptr<Trace> trace, int id) : trace_(std::move(trace)), id_(id) {
    SetPause(0);
  }

  ~ProbeAction() override {
    if (copy_)
      ++trace_->destroyed_copies;
  }

  Result result_ = Result::success;
  bool fail_clone_ = false;

  Entry* GetNewCopy() override {
    if (fail_clone_)
      throw std::runtime_error("injected action clone failure");
    auto copy = std::make_unique<ProbeAction>(trace_, id_);
    copy->ActionPause::operator=(*this);
    copy->result_ = result_;
    copy->copy_ = true;
    return copy.release();
  }

  BOOL StartAction(const Job* job) override {
    trace_->order.push_back(id_);
    trace_->observed_job = job;
    if (result_ == Result::standard_exception)
      throw std::runtime_error("injected worker action failure");
    if (result_ == Result::mfc_exception)
      throw new CountedException(trace_);
    if (result_ == Result::cancel)
      const_cast<Job*>(job)->RequestCancel();
    return result_ != Result::failure;
  }

 private:

  std::shared_ptr<Trace> trace_;
  int id_;
  bool copy_ = false;
};

void TestJobStateAndSnapshot() {
  group = "job snapshot";
  Scenario();
  Job job;
  Require(!job.GetActive() && !job.IsCancelled() && !job.GetThreadClass() && job.GetActions()->GetEntriesCount() == 0 &&
              std::wstring(job.GetScheduleName()).empty() && job.GetEventResult()->type == TYPE_NULL,
          "job defaults");
  job.SetActive(TRUE);
  Require(job.GetActive(), "set active");
  job.SetActive(FALSE);
  Require(!job.GetActive(), "clear active");
  Scenario();
  const auto trace = std::make_shared<Trace>();
  {
    ControlledSchedule source;
    source.SetAlias(L"snapshot \u0416 \u4f60\u597d");
    source.SetContext(DeviceContext());
    auto action = std::make_unique<ProbeAction>(trace, 7);
    action->SetAlias(L"snapshot action");
    source.GetActions()->AddEntry(action.release());
    job.SetSchedule(&source);
    Require(job.GetActions()->GetEntry(0) != source.GetActions()->GetEntry(0), "job retained live action pointer");
    source.SetAlias(L"changed source");
    source.SetContext(EventResult{});
    source.GetActions()->DeleteAll();
  }
  Require(std::wstring(job.GetScheduleName()) == L"snapshot \u0416 \u4f60\u597d" && SameResult(*job.GetEventResult(), DeviceContext()) &&
              std::wstring(const_cast<Entry*>(job.GetActions()->GetEntry(0))->GetAlias()) == L"snapshot action",
          "source mutation/deletion changed snapshot name/context/actions");
  job.StartActions();
  Require(trace->order == std::vector<int>{7} && trace->observed_job == &job, "snapshot execution after source destruction");
  Scenario();
  ControlledSchedule replacement;
  replacement.SetAlias(L"replacement");
  job.SetSchedule(&replacement);
  Require(job.GetActions()->GetEntriesCount() == 0 && std::wstring(job.GetScheduleName()) == L"replacement" &&
              job.GetEventResult()->type == TYPE_NULL && trace->destroyed_copies == 1,
          "replacing job snapshot retained prior actions/context");
  Scenario();
  job.RequestCancel();
  job.RequestCancel();
  job.SetSchedule(&replacement);
  job.SetActive(TRUE);
  Require(job.IsCancelled() && job.GetActive(), "cancellation was not idempotent/sticky or altered by active/snapshot state");
  replacement.GetActions()->AddEntry(new ProbeAction(trace, 9));
  job.SetSchedule(&replacement);
  const Entry* retained = job.GetActions()->GetEntry(0);
  Scenario();
  ControlledSchedule faulty;
  faulty.SetAlias(L"must not publish");
  faulty.GetActions()->AddEntry(new ProbeAction(trace, 1));
  auto bad = std::make_unique<ProbeAction>(trace, 2);
  bad->fail_clone_ = true;
  faulty.GetActions()->AddEntry(bad.release());
  bool threw = false;
  try {
    job.SetSchedule(&faulty);
  } catch (const std::runtime_error&) {
    threw = true;
  }
  Require(threw && job.GetActions()->GetEntriesCount() == 1 && job.GetActions()->GetEntry(0) == retained &&
              std::wstring(job.GetScheduleName()) == L"replacement" && job.GetEventResult()->type == TYPE_NULL &&
              trace->destroyed_copies == 2,
          "clone failure published partial snapshot or leaked partial clone");
}

void AddDeviceFolder(FoldersContainer* folders, const wchar_t* suffix) {
  auto folder = std::make_unique<FolderCustom>();
  folder->SetCustomType(CustomFolderType::EVENT_RESULT);
  folder->SetConfiguration(suffix);
  folders->AddEntry(folder.release());
}

void TestJobContextAndProgress() {
  group = "job context/progress";
  ControlledSchedule source;
  source.SetContext(DeviceContext());
  auto copy = std::make_unique<ActionCopy>();
  AddDeviceFolder(copy->GetSourceFolders(), L"copy-source");
  AddDeviceFolder(copy->GetDestinationFolders(), L"copy-target");
  auto sync = std::make_unique<ActionSync>();
  AddDeviceFolder(sync->GetSourceFolders(), L"sync-source");
  AddDeviceFolder(sync->GetDestinationFolders(), L"sync-target");
  auto archive = std::make_unique<Action7zip>();
  AddDeviceFolder(archive->GetSourceFolders(), L"archive-source");
  AddDeviceFolder(archive->GetDestinationFolders(), L"archive-target");
  auto remove = std::make_unique<ActionDelete>();
  AddDeviceFolder(remove->GetSourceFolders(), L"delete-source");
  source.GetActions()->AddEntry(copy.release());
  source.GetActions()->AddEntry(sync.release());
  source.GetActions()->AddEntry(archive.release());
  source.GetActions()->AddEntry(remove.release());
  Job job;
  job.SetSchedule(&source);
  auto* actions = const_cast<ActionsContainer*>(job.GetActions());
  const auto check_folder = [&](FoldersContainer* folders, const wchar_t* expected) {
    Require(folders->GetEntriesCount() == 1 && std::wstring(folders->GetEntry(0)->GetAlias()) == expected,
            "job event-relative folder binding");
  };
  Scenario();
  auto* job_copy = dynamic_cast<ActionCopy*>(actions->GetEntry(0));
  check_folder(job_copy->GetSourceFolders(), L"X:\\copy-source");
  check_folder(job_copy->GetDestinationFolders(), L"X:\\copy-target");
  Scenario();
  auto* job_sync = dynamic_cast<ActionSync*>(actions->GetEntry(1));
  check_folder(job_sync->GetSourceFolders(), L"X:\\sync-source");
  check_folder(job_sync->GetDestinationFolders(), L"X:\\sync-target");
  Scenario();
  auto* job_archive = dynamic_cast<Action7zip*>(actions->GetEntry(2));
  check_folder(job_archive->GetSourceFolders(), L"X:\\archive-source");
  check_folder(job_archive->GetDestinationFolders(), L"X:\\archive-target");
  Scenario();
  check_folder(dynamic_cast<ActionDelete*>(actions->GetEntry(3))->GetSourceFolders(), L"X:\\delete-source");

  Scenario();
  Job reused;
  reused.SetSchedule(&source);
  source.SetContext(EventResult{});
  reused.SetSchedule(&source);
  auto* reset_actions = const_cast<ActionsContainer*>(reused.GetActions());
  for (int index = 0; index < 2; ++index) {
    auto* reset_copy = dynamic_cast<ActionCopy*>(reset_actions->GetEntry(index));
    check_folder(reset_copy->GetSourceFolders(), L"");
    check_folder(reset_copy->GetDestinationFolders(), L"");
  }
  auto* reset_archive = dynamic_cast<Action7zip*>(reset_actions->GetEntry(2));
  check_folder(reset_archive->GetSourceFolders(), L"");
  check_folder(reset_archive->GetDestinationFolders(), L"");
  check_folder(dynamic_cast<ActionDelete*>(reset_actions->GetEntry(3))->GetSourceFolders(), L"");

  for (int index = 0; index < 3; ++index) {
    Scenario();
    auto* original = dynamic_cast<AdvancedFilter*>(source.GetActions()->GetEntry(index));
    auto* snapshot = dynamic_cast<AdvancedFilter*>(actions->GetEntry(index));
    Require(original && snapshot, "file action missing progress filter");
    std::unique_ptr<Entry> ordinary(source.GetActions()->GetEntry(index)->GetNewCopy());
    auto completed = BackupTime(static_cast<DWORD>(index + 1));
    snapshot->UpdateValues(&completed);
    Require(SameTime(original->GetTimeOfLastBackup(), completed) &&
                SameTime(dynamic_cast<AdvancedFilter*>(ordinary.get())->GetTimeOfLastBackup(), FILETIME{}),
            "job did not publish to original or ordinary clone shared progress");
  }
  Scenario();
  source.GetActions()->DeleteAll();
  auto completed = BackupTime(10);
  job_copy->UpdateValues(&completed);
  Require(SameTime(job_copy->GetTimeOfLastBackup(), completed), "job lost local progress after origin destruction");
  check_folder(job_sync->GetSourceFolders(), L"X:\\sync-source");
}

class TestedJobs : public JobsContainer {
 public:

  std::function<void()> destroying_;

  ~TestedJobs() override {
    if (destroying_)
      destroying_();
  }

  bool refuse_worker_ = false;
  int create_calls_ = 0;

  static UINT Run(Job* job) {
    return StartTheThread(job);
  }

  Job* At(size_t index) {
    return jobs_.at(index).get();
  }

 protected:

  CWinThread* CreateWorker(Job* job) override {
    ++create_calls_;
    return refuse_worker_ ? nullptr : JobsContainer::CreateWorker(job);
  }
};

MessageIconType LastIcon() {
  backup::ui::DrainNativeReports(Core());
  auto* log = Core()->GetMessages();
  std::lock_guard<std::recursive_mutex> lock(*log->GetCriticalSection());
  Require(log->GetEntriesCount() > 0, "job log missing");
  return static_cast<Message*>(log->GetEntry(log->GetEntriesCount() - 1))->GetIcon();
}

void TestJobExecution() {
  group = "job execution";
  for (const auto result : {ProbeAction::Result::success,
                            ProbeAction::Result::failure,
                            ProbeAction::Result::cancel,
                            ProbeAction::Result::standard_exception,
                            ProbeAction::Result::mfc_exception}) {
    Scenario();
    auto trace = std::make_shared<Trace>();
    ControlledSchedule source;
    for (int id = 1; id <= 3; ++id) {
      auto action = std::make_unique<ProbeAction>(trace, id);
      if (id == 2)
        action->result_ = result;
      source.GetActions()->AddEntry(action.release());
    }
    Job job;
    job.SetSchedule(&source);
    job.SetActive(TRUE);
    Require(TestedJobs::Run(&job) == 0 && !job.GetActive() && trace->observed_job == &job &&
                trace->order == (result == ProbeAction::Result::success ? std::vector<int>{1, 2, 3} : std::vector<int>{1, 2}),
            "action ordering/failure/cancellation or worker completion");
    const bool exception = result == ProbeAction::Result::standard_exception || result == ProbeAction::Result::mfc_exception;
    Require(LastIcon() == (exception                                ? MICON_ERROR
                           : result == ProbeAction::Result::success ? MICON_DONE
                                                                    : MICON_WARNING),
            "worker/action outcome log severity");
    Require(trace->deleted_exceptions == (result == ProbeAction::Result::mfc_exception ? 1 : 0), "MFC exception was not deleted");
  }
  Scenario();
  auto trace = std::make_shared<Trace>();
  ControlledSchedule source;
  source.GetActions()->AddEntry(new ProbeAction(trace, 1));
  Job cancelled;
  cancelled.SetSchedule(&source);
  cancelled.RequestCancel();
  cancelled.SetActive(TRUE);
  TestedJobs::Run(&cancelled);
  Require(trace->order.empty() && !cancelled.GetActive() && LastIcon() == MICON_WARNING,
          "pre-cancelled job executed action or stayed active");
  Scenario();
  Job empty;
  empty.SetActive(TRUE);
  Require(TestedJobs::Run(&empty) == 0 && !empty.GetActive() && LastIcon() == MICON_DONE, "empty worker did not complete");
  Scenario();
  Require(TestedJobs::Run(nullptr) == 0, "null worker entry contract");
}

class Signal {
 public:

  Signal() : handle_(CreateEvent(nullptr, TRUE, FALSE, nullptr)) {
    Require(handle_ != nullptr, "worker signal creation");
  }

  ~Signal() {
    CloseHandle(handle_);
  }

  Signal(const Signal&) = delete;
  Signal& operator=(const Signal&) = delete;

  void Set() {
    SetEvent(handle_);
  }

  bool Wait(DWORD timeout = 5000) {
    return WaitForSingleObject(handle_, timeout) == WAIT_OBJECT_0;
  }

 private:

  HANDLE handle_;
};

struct Gate {
  explicit Gate(int count) : expected(count) {
  }

  Signal entered;
  Signal release;
  const int expected;
  std::atomic<int> started{0};
  std::atomic<int> finished{0};
  std::atomic<int> cancelled{0};
  std::atomic<int> destroyed{0};
  std::atomic<bool> timed_out{false};
};

class GateAction : public ActionPause {
 public:

  explicit GateAction(std::shared_ptr<Gate> gate) : gate_(std::move(gate)) {
  }

  ~GateAction() override {
    if (copy_)
      ++gate_->destroyed;
  }

  Entry* GetNewCopy() override {
    auto copy = std::make_unique<GateAction>(gate_);
    copy->copy_ = true;
    return copy.release();
  }

  BOOL StartAction(const Job* job) override {
    if (++gate_->started == gate_->expected)
      gate_->entered.Set();
    if (!gate_->release.Wait())
      gate_->timed_out = true;
    if (job->IsCancelled())
      ++gate_->cancelled;
    ++gate_->finished;
    return !job->IsCancelled();
  }

 private:

  std::shared_ptr<Gate> gate_;
  bool copy_ = false;
};

struct ReleaseOnExit {
  std::shared_ptr<Gate> gate;

  ~ReleaseOnExit() {
    gate->release.Set();
  }
};

void TestWorkerAdmissionAndLifetime() {
  group = "workers";
  ControlledSchedule source;
  source.SetAlias(L"harmless worker");
  Scenario();
  TestedJobs failed;
  failed.refuse_worker_ = true;
  Require(!failed.StartNew(nullptr) && failed.create_calls_ == 0 && failed.GetSize() == 0, "null submission attempted worker creation");
  auto trace = std::make_shared<Trace>();
  source.GetActions()->AddEntry(new ProbeAction(trace, 1));
  Require(!failed.StartNew(&source) && failed.create_calls_ == 1 && failed.GetSize() == 0 && trace->destroyed_copies == 1 &&
              LastIcon() == MICON_ERROR,
          "worker creation failure accepted/leaked job or lost diagnostic");
  source.GetActions()->DeleteAll();
  Scenario();
  auto action = std::make_unique<ProbeAction>(trace, 1);
  action->fail_clone_ = true;
  source.GetActions()->AddEntry(action.release());
  bool threw = false;
  try {
    failed.StartNew(&source);
  } catch (const std::runtime_error&) {
    threw = true;
  }
  Require(threw && failed.create_calls_ == 1 && failed.GetSize() == 0, "snapshot failure created worker or queued partial job");
  source.GetActions()->DeleteAll();

  const auto limit = static_cast<int>(JobsContainer::WorkerLimit());
  Require(limit == 4, "worker limit policy changed");
  auto gate = std::make_shared<Gate>(limit);
  TestedJobs workers;
  ReleaseOnExit release{gate};
  source.GetActions()->AddEntry(new GateAction(gate));
  Scenario();
  for (int index = 0; index < limit; ++index)
    Require(workers.StartNew(&source), "worker admission below limit");
  Require(gate->entered.Wait() && workers.GetSize() == limit && workers.create_calls_ == limit, "workers did not enter controlled gate");
  for (int index = 0; index < limit; ++index)
    Require(workers.At(index)->GetActive() && workers.At(index)->GetThreadClass() &&
                workers.At(index)->GetThreadClass()->m_bAutoDelete == FALSE,
            "worker active state/thread ownership");
  Scenario();
  Require(!workers.StartNew(&source) && workers.create_calls_ == limit && workers.GetSize() == limit,
          "admission exceeded active worker limit");
  workers.FreeMemory();
  Require(workers.GetSize() == limit && gate->destroyed == 0, "active job reclaimed");
  Scenario();
  workers.CancelAll();
  for (int index = 0; index < limit; ++index)
    Require(workers.At(index)->IsCancelled(), "CancelAll omitted active job");
  gate->release.Set();
  workers.WaitForAll();
  Require(gate->finished == limit && gate->cancelled == limit && !gate->timed_out && workers.GetSize() == limit,
          "join lost worker/cancellation or reclaimed before FreeMemory");
  for (int index = 0; index < limit; ++index)
    Require(!workers.At(index)->GetActive(), "completed worker remained active");
  Scenario();
  source.GetActions()->DeleteAll();
  Require(workers.StartNew(&source) && workers.GetSize() == limit + 1, "completed retained jobs incorrectly consumed active worker budget");
  workers.WaitForAll();
  workers.FreeMemory();
  workers.FreeMemory();
  workers.CancelAll();
  Require(workers.GetSize() == 0 && gate->destroyed == limit, "completed jobs/actions not reclaimed exactly once");

  Scenario();
  auto destructor_gate = std::make_shared<Gate>(1);
  source.GetActions()->AddEntry(new GateAction(destructor_gate));
  Signal destructor_started;
  auto owner = std::make_unique<TestedJobs>();
  Require(owner->StartNew(&source), "destructor worker admission");
  ReleaseOnExit destructor_release{destructor_gate};
  Require(destructor_gate->entered.Wait() && destructor_gate->finished == 0, "destructor fixture did not retain an active worker");
  owner->destroying_ = [&] {
    destructor_started.Set();
  };
  std::atomic<bool> destruction_observed{false};
  std::thread releaser([&] {
    destruction_observed = destructor_started.Wait();
    destructor_gate->release.Set();
  });
  owner.reset();
  const int finished_when_destroyed = destructor_gate->finished;
  releaser.join();
  Require(destruction_observed && finished_when_destroyed == 1 && destructor_gate->cancelled == 0 && destructor_gate->destroyed == 1 &&
              !destructor_gate->timed_out,
          "container/job destruction failed to join active worker before releasing snapshot");
}
}  // namespace

void RunSchedulingTests() {
  struct SettingsRestore {
    BOOL beep = Core()->GetSystemSet()->beep_on_errors_;
    BOOL sizes = Core()->GetSystemSet()->check_folders_size_;

    ~SettingsRestore() {
      Core()->GetSystemSet()->beep_on_errors_ = beep;
      Core()->GetSystemSet()->check_folders_size_ = sizes;
    }
  } restore;

  Core()->GetSystemSet()->beep_on_errors_ = FALSE;
  Core()->GetSystemSet()->check_folders_size_ = FALSE;
  RunDomainAdapterTests();
  scenarios = 0;
  group = "schedule model";
  TestScheduleModel();
  TestSubmission();
  TestOneShotRemoval();
  TestEditor();
  std::cout << "schedules: " << scenarios << " model/submission/editor scenarios passed\n";
  const size_t before = scenarios;
  TestJobStateAndSnapshot();
  TestJobContextAndProgress();
  TestJobExecution();
  TestWorkerAdmissionAndLifetime();
  std::cout << "jobs: " << scenarios - before << " snapshot/execution/worker scenarios passed\n";
  std::cout << "schedules/jobs passed " << scenarios << " scenarios; actions in memory, workers controlled by signals\n";
}
