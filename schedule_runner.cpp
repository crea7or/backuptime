#include "stdafx.h"

#include "schedule_runner.h"

#include <atomic>

#include "job.h"
#include "logging.h"
#include "schedules_container.h"

struct ScheduleRunner::RunningJob
{
  std::unique_ptr<Job> job;
  std::thread thread;
  std::atomic<bool> finished{ false };
};

ScheduleRunner::ScheduleRunner( SchedulesContainer* schedulesPtr )
    : schedules( schedulesPtr ), host( NULL ), hostLink( std::make_shared<ScheduleRunnerHostLink>())
{}

ScheduleRunner::~ScheduleRunner()
{
  // Leaving the application does not wait for running backups; such jobs keep their own
  // reference to their data and end with the process, and reach no host any more.
  hostLink->Set( NULL );
  for ( auto& running : jobs )
  {
    if ( running->finished )
    {
      running->thread.join();
    }
    else
    {
      running->thread.detach();
    }
  }
}

void ScheduleRunner::SetHost( ScheduleRunnerHost* hostPtr )
{
  host = hostPtr;
  hostLink->Set( hostPtr );
}

int ScheduleRunner::HandleEvent( const EVENT_DATA& eventData )
{
  // the schedule list may shrink below, so work on a list of the current entries
  std::vector<Schedule*> candidates;
  for ( int index = 0; index < schedules->GetEntriesCount(); ++index )
  {
    candidates.push_back( dynamic_cast< Schedule* >( schedules->GetEntry( index )));
  }

  int started = 0;
  std::vector<Schedule*> finishedOnes;
  for ( Schedule* schedulePtr : candidates )
  {
    if ( schedulePtr == NULL || !schedulePtr->IsActive() || !schedulePtr->Check( eventData ))
    {
      continue;
    }
    if ( schedulePtr->Activate( schedulePtr->GetEventResult()))
    {
      Logging::Info( L"Schedule: '%s' - started by event '%s'%s%s.", schedulePtr->GetAlias(), schedulePtr->GetEventResult().eventName.c_str(),
                     schedulePtr->GetEventResult().eventData.empty() ? L"" : L", ",
                     schedulePtr->GetEventResult().eventData.c_str());
      Start( schedulePtr, schedulePtr->GetEventResult());
      ++started;
    }
    if ( schedulePtr->IsDeleteAfterEvent())
    {
      finishedOnes.push_back( schedulePtr );
    }
  }

  // the started jobs hold their own copies, so the schedules can go right away
  for ( Schedule* schedulePtr : finishedOnes )
  {
    Logging::Info( L"Schedule: '%s' - deleted after its event, as set.", schedulePtr->GetAlias());
    if ( host != NULL )
    {
      host->OnScheduleRemoving( schedulePtr );
    }
    schedules->DeleteEntry( schedulePtr );
  }
  return started;
}

BOOL ScheduleRunner::RunNow( Schedule* schedulePtr )
{
  EVENT_RESULT trigger;  // its time is now
  if ( schedulePtr == NULL || !schedulePtr->Activate( trigger ))
  {
    return FALSE;
  }
  Start( schedulePtr, trigger );
  return TRUE;
}

void ScheduleRunner::Start( Schedule* schedulePtr, const EVENT_RESULT& trigger )
{
  auto running = std::make_shared<RunningJob>();
  running->job.reset( new Job( schedulePtr, trigger, hostLink ));
  jobs.push_back( running );
  // the thread keeps the job alive by itself, see the destructor
  running->thread = std::thread( [ running ]()
  {
    running->job->Run();
    running->finished = true;
  } );
}

BOOL ScheduleRunner::CollectFinishedJobs()
{
  BOOL changed = FALSE;
  for ( auto iterator = jobs.begin(); iterator != jobs.end(); )
  {
    std::shared_ptr<RunningJob> running = *iterator;
    if ( !running->finished )
    {
      ++iterator;
      continue;
    }
    running->thread.join();
    Schedule* schedulePtr = schedules->FindByRuntimeId( running->job->GetScheduleId());
    if ( schedulePtr != NULL )
    {
      running->job->ApplyProgress( schedulePtr );
      changed = TRUE;
    }
    iterator = jobs.erase( iterator );
  }
  return changed;
}

int ScheduleRunner::GetRunningJobsCount() const
{
  int count = 0;
  for ( const auto& running : jobs )
  {
    if ( !running->finished )
    {
      ++count;
    }
  }
  return count;
}

BOOL ScheduleRunner::WaitForJobs( DWORD milliseconds )
{
  const ULONGLONG deadline = GetTickCount64() + milliseconds;
  while ( GetRunningJobsCount() > 0 )
  {
    if ( GetTickCount64() >= deadline )
    {
      return FALSE;
    }
    Sleep( 10 );
  }
  return TRUE;
}
