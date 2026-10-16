// Document modified at : Tuesday, April 27, 2010 1:26:56 AM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"

#include "job.h"

#include "actions_container.h"
#include "schedule.h"
#include "ui/native_reporting.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

Job::Job() {
  active_ = false;
}

Job::~Job() {
  if (thread_) {
    WaitForSingleObject(thread_->m_hThread, INFINITE);
  }
}

void Job::SetSchedule(Schedule* schedule) {
  actions_container_ = *schedule->GetActions();
  trigger_result_ = schedule->GetEventResult();
  for (int i = 0; i < actions_container_.GetEntriesCount(); ++i) {
    AdvancedFilter* snapshot = dynamic_cast<AdvancedFilter*>(actions_container_.GetEntry(i));
    const AdvancedFilter* source = dynamic_cast<AdvancedFilter*>(schedule->GetActions()->GetEntry(i));
    if (snapshot && source) {
      snapshot->BindJobProgress(*source);
    }
    Entry* action = actions_container_.GetEntry(i);
    if (ActionCopy* copy = dynamic_cast<ActionCopy*>(action)) {
      copy->GetSourceFolders()->SetEventData(trigger_result_);
      copy->GetDestinationFolders()->SetEventData(trigger_result_);
    } else if (Action7zip* archive = dynamic_cast<Action7zip*>(action)) {
      archive->GetSourceFolders()->SetEventData(trigger_result_);
      archive->GetDestinationFolders()->SetEventData(trigger_result_);
    } else if (ActionDelete* remove = dynamic_cast<ActionDelete*>(action)) {
      remove->GetSourceFolders()->SetEventData(trigger_result_);
    }
  }
  name_ = schedule->GetAlias();
}

const ActionsContainer* Job::GetActions() const {
  return &actions_container_;
}

void Job::SetActive(const BOOL active) {
  active_.store(active != FALSE);
}

BOOL Job::GetActive() {
  return active_.load() ? TRUE : FALSE;
}

LPCWSTR Job::GetScheduleName() const {
  return name_;
}

void Job::StartActions() {
  actions_container_.StartActions(this);
}

void Job::Report(const backup::engine::Report& report) const {
  backup::ui::QueueNativeReport(report);
}

void Job::SetThreadClass(CWinThread* thread) {
  thread_.reset(thread);
}

CWinThread* Job::GetThreadClass() {
  return thread_.get();
}

EventResult* Job::GetEventResult() {
  return &trigger_result_;
}
