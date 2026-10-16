// Document modified at : Sunday, May 16, 2010 3:54:48 AM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"

#include "actions_container.h"

#include <chrono>

#include "engine/chain.h"
#include "job.h"
#include "schedule.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

ActionsContainer::ActionsContainer() {
  user_access_ = FALSE;
}

ActionsContainer::~ActionsContainer() {
}

ActionsContainer& ActionsContainer::operator=(const ActionsContainer& action_objects_container) {
  AbstractContainer::operator=(action_objects_container);
  return *this;
}

ActionsContainer::ActionsContainer(const ActionsContainer& action_objects_container) {
  *this = action_objects_container;
}

EntryPointer ActionsContainer::GetNew(const EntryType entry_type) {
  EntryPointer entry = NULL;
  switch (entry_type) {
    case TYPE_ACTION_COPY:
      entry = new ActionCopy;
      break;
    case TYPE_ACTION_SYNC:
      entry = new ActionSync;
      break;
    case TYPE_ACTION_EXECUTE:
      entry = new ActionExecute;
      break;
    case TYPE_ACTION_SHOWMESSAGE:
      entry = new ActionShowMessage;
      break;
    case TYPE_ACTION_PLAYSOUND:
      entry = new ActionPlaySound;
      break;
    case TYPE_ACTION_PAUSE:
      entry = new ActionPause;
      break;
    case TYPE_ACTION_7ZIP:
      entry = new Action7zip;
      break;
    case TYPE_ACTION_DELETE:
      entry = new ActionDelete;
      break;
    case TYPE_ACTION_POWER:
      entry = new ActionPower;
      break;
  }
  return entry;
}

void ActionsContainer::StartActions(const Job* job) {
  using backup::engine::EventCode;
  using backup::engine::Report;
  Report started{EventCode::job_started};
  started.source = job->GetScheduleName();
  job->Report(started);
  const auto begin = std::chrono::steady_clock::now();
  const auto elapsed = [](std::chrono::steady_clock::time_point time) {
    return static_cast<DWORD>(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - time).count());
  };
  const auto result = backup::engine::RunChain(static_cast<size_t>(GetEntriesCount()), *job, [&](size_t i) {
    auto* action = dynamic_cast<Action*>(GetEntry(static_cast<int>(i)));
    if (!action)
      return false;
    const auto action_begin = std::chrono::steady_clock::now();
    const BOOL completed = action->StartAction(job);
    Report report{EventCode::action_finished};
    report.source = job->GetScheduleName();
    report.target = action->GetAlias();
    report.success = completed != FALSE;
    report.action_index = i;
    job->Report(report);
    action_time_ = elapsed(action_begin);
    Report timing{EventCode::action_duration};
    timing.source = action->GetAlias();
    timing.elapsed = action_time_;
    job->Report(timing);
    if (!completed)
      job->Report({EventCode::chain_stopped});
    return completed != FALSE;
  });
  if (result.cancelled)
    job->Report({EventCode::cancelled});
  schedule_time_ = elapsed(begin);
  Report timing{EventCode::job_duration};
  timing.source = job->GetScheduleName();
  timing.elapsed = schedule_time_;
  job->Report(timing);
  Report finished{EventCode::job_finished};
  finished.source = job->GetScheduleName();
  finished.success = result.success;
  job->Report(finished);
}
