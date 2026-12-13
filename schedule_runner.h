#pragma once

#include <memory>
#include <future>
#include <mutex>
#include <thread>
#include <vector>

#include "event.h"

class Job;
class Schedule;
class SchedulesContainer;

// What the runner needs from whoever hosts it: the application window today, a
// Windows service later. It must not assume a desktop exists.
class ScheduleRunnerHost
{
public:
  virtual ~ScheduleRunnerHost() {}

  // Controlling thread: a schedule with "delete after event" fired and is about to be
  // deleted; drop every reference to it (list items, selections).
  virtual void OnScheduleRemoving( Schedule* schedulePtr ) = 0;

  // Job thread: enqueue text for the host to display.
  virtual void ShowUserMessage( LPCWSTR text ) = 0;
  virtual void OnJobsChanged() {}
  virtual std::future<void> SaveBeforePowerAction() { return {}; }
};

// Clearing the host waits until no job is talking to the old host.
class ScheduleRunnerHostLink
{
public:
  void Set( ScheduleRunnerHost* hostPtr )
  {
    std::lock_guard<std::mutex> lock( mutex );
    host = hostPtr;
  }

  // FALSE when there is no host to show the text
  BOOL ShowUserMessage( LPCWSTR text )
  {
    std::lock_guard<std::mutex> lock( mutex );
    if ( host == NULL )
    {
      return FALSE;
    }
    host->ShowUserMessage( text );
    return TRUE;
  }

  std::future<void> SaveBeforePowerAction()
  {
    std::lock_guard<std::mutex> lock( mutex );
    return host ? host->SaveBeforePowerAction() : std::future<void>();
  }

  void NotifyJobsChanged()
  {
    std::lock_guard<std::mutex> lock( mutex );
    if ( host )
    {
      host->OnJobsChanged();
    }
  }

private:
  std::mutex mutex;
  ScheduleRunnerHost* host = NULL;
};

// Decides which schedules run and runs them on worker threads. Holds no window or UI
// state, so it can move into a service unchanged. All methods except the host's
// ShowUserMessage are called on one controlling thread (the UI thread today); jobs
// only touch their own copies of the actions while they run.
class ScheduleRunner
{
public:
  struct ActiveJob
  {
    UINT_PTR id;
    CString scheduleName;
    CString actionName;
    bool stopping;
  };

  std::vector<ActiveJob> GetActiveJobs() const;
  void StopJob( UINT_PTR id );
  // Request cancellation, join every worker, and collect completed progress.
  BOOL StopAndJoinJobs();
  explicit ScheduleRunner( SchedulesContainer* schedules );
  ~ScheduleRunner();

  void SetHost( ScheduleRunnerHost* host );

  // Offers an event (time tick, device change) to every active schedule, starts the
  // ones that match and deletes the matched ones marked "delete after event".
  // Returns how many jobs were started.
  int HandleEvent( const EVENT_DATA& eventData );

  // Starts a schedule now, as if one of its events fired; FALSE if it is inactive.
  BOOL RunNow( Schedule* schedulePtr );

  // Removes finished jobs and hands their progress back to the schedules that still
  // exist. Returns TRUE when a schedule changed and should be saved.
  BOOL CollectFinishedJobs();

  int GetRunningJobsCount() const;

  // Waits until every job finished or the timeout passed; TRUE when none is left
  // running. Finished jobs still need CollectFinishedJobs.
  BOOL WaitForJobs( DWORD milliseconds );

private:

  struct RunningJob;

  BOOL Start( Schedule* schedulePtr, const EVENT_RESULT& trigger );

  SchedulesContainer* schedules;
  ScheduleRunnerHost* host;
  std::shared_ptr<ScheduleRunnerHostLink> hostLink;
  std::vector<std::unique_ptr<RunningJob>> jobs;
  UINT_PTR nextJobId = 1;

  ScheduleRunner( const ScheduleRunner& ) = delete;
  ScheduleRunner& operator=( const ScheduleRunner& ) = delete;
};
