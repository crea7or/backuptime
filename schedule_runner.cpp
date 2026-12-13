#include "stdafx.h"

#include "schedule_runner.h"

#include <atomic>

#include "job.h"
#include "logging.h"
#include "schedules_container.h"

struct ScheduleRunner::RunningJob
{
  UINT_PTR id;
  std::unique_ptr<Job> job;
  std::thread thread;
  std::atomic<bool> finished{ false };
};

ScheduleRunner::ScheduleRunner( SchedulesContainer* schedulesPtr )
    : schedules( schedulesPtr ), host( NULL ), hostLink( std::make_shared<ScheduleRunnerHostLink>())
{}

ScheduleRunner::~ScheduleRunner()
{
  hostLink->Set( NULL );
  StopAndJoinJobs();
}

BOOL ScheduleRunner::StopAndJoinJobs()
{
  for ( const auto& running : jobs )
  {
    running->job->RequestStop();
  }
  for ( const auto& running : jobs )
  {
    running->thread.join();
  }
  return CollectFinishedJobs();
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
      started += Start( schedulePtr, schedulePtr->GetEventResult());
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
  return Start( schedulePtr, trigger );
}

BOOL ScheduleRunner::Start( Schedule* schedulePtr, const EVENT_RESULT& trigger )
{
  auto entry = std::make_unique<RunningJob>();
  entry->id = nextJobId++;
  entry->job = std::make_unique<Job>( schedulePtr, trigger, hostLink );
  RunningJob* running = entry.get();
  jobs.push_back( std::move( entry ) );
  try
  {
    running->thread = std::thread( [ running, link = hostLink ]()
    {
      try
      {
        running->job->Run();
      }
      catch ( CException* error )
      {
        TCHAR reason[512] = L"";
        error->GetErrorMessage( reason, _countof( reason ) );
        error->Delete();
        Logging::Error( L"Schedule: '%s' - job failed: %s.", running->job->GetScheduleName(), reason );
      }
      catch ( ... )
      {
        Logging::Error( L"Schedule: '%s' - job failed with an unexpected exception.", running->job->GetScheduleName() );
      }
      running->finished = true;
      link->NotifyJobsChanged();
    } );
  }
  catch ( const std::system_error& error )
  {
    jobs.pop_back();
    Logging::Error( L"Schedule: '%s' - could not start worker: %hs.", schedulePtr->GetAlias(), error.what() );
    return FALSE;
  }
  hostLink->NotifyJobsChanged();
  return TRUE;
}

BOOL ScheduleRunner::CollectFinishedJobs()
{
  BOOL changed = FALSE;
  for ( auto iterator = jobs.begin(); iterator != jobs.end(); )
  {
    const auto& running = *iterator;
    if ( !running->finished )
    {
      ++iterator;
      continue;
    }
    if ( running->thread.joinable() )
    {
      running->thread.join();
    }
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

std::vector<ScheduleRunner::ActiveJob> ScheduleRunner::GetActiveJobs() const
{
  std::vector<ActiveJob> active;
  for ( const auto& running : jobs )
  {
    if ( !running->finished )
    {
      active.push_back( { running->id, running->job->GetScheduleName(),
                          running->job->GetCurrentAction(), running->job->IsStopRequested() } );
    }
  }
  return active;
}

void ScheduleRunner::StopJob( UINT_PTR id )
{
  for ( const auto& running : jobs )
  {
    if ( running->id == id && !running->finished )
    {
      running->job->RequestStop();
      hostLink->NotifyJobsChanged();
      return;
    }
  }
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
