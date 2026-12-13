// Document modified at : Tuesday, April 27, 2010 1:27:02 AM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include <memory>
#include <atomic>
#include <condition_variable>
#include <mutex>
#include <vector>

#include "event.h"
#include "actions_container.h"

class Schedule;
class ScheduleRunnerHostLink;

// One run of a schedule. It works on its own copies of the schedule's actions, so the
// schedule can be edited or deleted while the job runs on its thread. Progress such as
// the time of the last backup is handed back by ScheduleRunner on the controlling thread.
class Job
{
public:
  Job( Schedule* schedulePtr, const EVENT_RESULT& trigger, std::shared_ptr<ScheduleRunnerHostLink> host );
  ~Job();

  // Runs every action; called once, on the job thread
  void Run();
  void RequestStop();
  bool IsStopRequested() const;
  bool WaitForStop( DWORD milliseconds ) const;
  bool PreparePowerAction() const;
  void SetCurrentAction( LPCWSTR name ) const;
  CString GetCurrentAction() const;

  LPCWSTR GetScheduleName() const;
  uint64_t GetScheduleId() const;
  const EVENT_RESULT& GetEventResult() const;
  const ActionsContainer* GetActions() const;

  // For actions that need the user's attention; safe to call from the job thread
  void ShowUserMessage( LPCWSTR text ) const;

  // Copies progress of finished actions to their originals in the schedule, when the
  // schedule and the action still exist; controlling thread only, after Run returned
  void ApplyProgress( Schedule* schedulePtr ) const;

private:

  struct ActionOrigin
  {
    uint64_t runtimeId;
    FILETIME lastBackupAtStart;
    DWORD backupsSinceFullAtStart;
  };

  CString m_csName;
  std::atomic<bool> stopRequested{ false };
  mutable std::mutex stopMutex;
  mutable std::condition_variable stopCondition;
  mutable std::mutex actionMutex;
  mutable CString currentAction;
  uint64_t scheduleId;
  EVENT_RESULT triggerResult;
  std::shared_ptr<ScheduleRunnerHostLink> host;
  ActionsContainer m_ceActionsContainer;
  std::vector<ActionOrigin> origins;  // one per action, in order

  Job( const Job& ) = delete;
  Job& operator=( const Job& ) = delete;
};

typedef Job* LPJOB;
