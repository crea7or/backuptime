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

void Job::SetSchedule(Schedule* schedulePtr) {
  m_ceActionsContainer = *schedulePtr->GetActions();
  triggerResult = schedulePtr->GetEventResult();
  for (int i = 0; i < m_ceActionsContainer.GetEntriesCount(); ++i) {
    AdvancedFilter* snapshot = dynamic_cast<AdvancedFilter*>(m_ceActionsContainer.GetEntry(i));
    const AdvancedFilter* source = dynamic_cast<AdvancedFilter*>(schedulePtr->GetActions()->GetEntry(i));
    if (snapshot && source) {
      snapshot->BindJobProgress(*source);
    }
    Entry* action = m_ceActionsContainer.GetEntry(i);
    if (ActionCopy* copy = dynamic_cast<ActionCopy*>(action)) {
      copy->GetSourceFolders()->SetEventData(triggerResult);
      copy->GetDestinationFolders()->SetEventData(triggerResult);
    } else if (Action7zip* archive = dynamic_cast<Action7zip*>(action)) {
      archive->GetSourceFolders()->SetEventData(triggerResult);
      archive->GetDestinationFolders()->SetEventData(triggerResult);
    } else if (ActionDelete* remove = dynamic_cast<ActionDelete*>(action)) {
      remove->GetSourceFolders()->SetEventData(triggerResult);
    }
  }
  m_csName = schedulePtr->GetAlias();
}

const ActionsContainer* Job::GetActions() const {
  return &m_ceActionsContainer;
}

void Job::SetActive(const BOOL l_boolActive) {
  active_.store(l_boolActive != FALSE);
}

BOOL Job::GetActive() {
  return active_.load() ? TRUE : FALSE;
}

LPCWSTR Job::GetScheduleName() const {
  return m_csName;
}

void Job::StartActions() {
  m_ceActionsContainer.StartActions(this);
}

void Job::Report(const backup::engine::Report& report) const {
  backup::ui::QueueNativeReport(report);
}

void Job::SetThreadClass(CWinThread* lp_mfcThread) {
  thread_.reset(lp_mfcThread);
}

CWinThread* Job::GetThreadClass() {
  return thread_.get();
}

EVENT_RESULT* Job::GetEventResult() {
  return &triggerResult;
}
