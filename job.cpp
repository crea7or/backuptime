// Document modified at : Tuesday, April 27, 2010 1:26:56 AM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"
#include "job.h"
#include "schedule.h"
#include "schedule_runner.h"
#include "actions_container.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

Job::Job( Schedule* schedulePtr, const EVENT_RESULT& trigger, std::shared_ptr<ScheduleRunnerHostLink> hostPtr )
{
  m_csName = schedulePtr->GetAlias();
  scheduleId = schedulePtr->GetRuntimeId();
  triggerResult = trigger;
  host = hostPtr;

  LPACTIONSCONTAINER actions = schedulePtr->GetActions();
  for ( int index = 0; index < actions->GetEntriesCount(); ++index )
  {
    LPENTRY original = actions->GetEntry( index );
    LPENTRY copy = original->GetNewCopy();
    ActionOrigin origin = { original->GetRuntimeId(), {}, 0 };
    AdvancedFilter* progress = dynamic_cast< AdvancedFilter* >( copy );
    if ( progress != NULL )
    {
      progress->DetachParentCopy();
      origin.lastBackupAtStart = *progress->GetTimeOfLastBackUpPtr();
      origin.backupsSinceFullAtStart = progress->GetBackupsSinceFullSource();
    }
    m_ceActionsContainer.AddEntry( copy );
    origins.push_back( origin );
  }
}

Job::~Job()
{}

void Job::Run()
{
  m_ceActionsContainer.StartActions( this );
}

void Job::RequestStop()
{
  {
    std::lock_guard<std::mutex> lock( stopMutex );
    stopRequested = true;
  }
  stopCondition.notify_all();
}

bool Job::IsStopRequested() const
{
  return stopRequested;
}

bool Job::WaitForStop( DWORD milliseconds ) const
{
  std::unique_lock<std::mutex> lock( stopMutex );
  return stopCondition.wait_for( lock, std::chrono::milliseconds( milliseconds ),
                                 [this] { return IsStopRequested(); } );
}

bool Job::PreparePowerAction() const
{
  if ( IsStopRequested() )
  {
    return false;
  }
  auto saved = host ? host->SaveBeforePowerAction() : std::future<void>();
  if ( saved.valid() )
  {
    while ( saved.wait_for( std::chrono::milliseconds( 50 ) ) != std::future_status::ready )
    {
      if ( IsStopRequested() )
      {
        return false;
      }
    }
    saved.get();
  }
  return !IsStopRequested();
}

void Job::SetCurrentAction( LPCWSTR name ) const
{
  {
    std::lock_guard<std::mutex> lock( actionMutex );
    if ( currentAction == name )
    {
      return;
    }
    currentAction = name;
  }
  if ( host )
  {
    host->NotifyJobsChanged();
  }
}

CString Job::GetCurrentAction() const
{
  std::lock_guard<std::mutex> lock( actionMutex );
  return currentAction;
}

LPCWSTR Job::GetScheduleName() const
{
  return m_csName;
}

uint64_t Job::GetScheduleId() const
{
  return scheduleId;
}

const EVENT_RESULT& Job::GetEventResult() const
{
  return triggerResult;
}

const ActionsContainer* Job::GetActions() const
{
  return &m_ceActionsContainer;
}

void Job::ShowUserMessage( LPCWSTR text ) const
{
  // without a host (no window, a service) the text at least reaches the log
  if ( host == NULL || !host->ShowUserMessage( text ))
  {
    Core()->GetMessages()->AddMessage( text, MICON_INFO );
  }
}

void Job::ApplyProgress( Schedule* schedulePtr ) const
{
  LPACTIONSCONTAINER originals = schedulePtr->GetActions();
  ActionsContainer* copies = const_cast< ActionsContainer* >( &m_ceActionsContainer );
  for ( size_t index = 0; index < origins.size(); ++index )
  {
    AdvancedFilter* copy = dynamic_cast< AdvancedFilter* >( copies->GetEntry( int( index )));
    if ( copy == NULL )
    {
      continue;
    }
    // unchanged progress means the action failed; the original may have been edited since
    const FILETIME* last = copy->GetTimeOfLastBackUpPtr();
    if ( CompareFileTime( last, &origins[ index ].lastBackupAtStart ) == 0 &&
         copy->GetBackupsSinceFullSource() == origins[ index ].backupsSinceFullAtStart )
    {
      continue;
    }
    for ( int candidate = 0; candidate < originals->GetEntriesCount(); ++candidate )
    {
      if ( originals->GetEntry( candidate )->GetRuntimeId() == origins[ index ].runtimeId )
      {
        AdvancedFilter* original = dynamic_cast< AdvancedFilter* >( originals->GetEntry( candidate ));
        if ( original != NULL )
        {
          original->SetTimeOfLastBackup( const_cast< FILETIME* >( last ));
          original->SetBackupsSinceFullSource( copy->GetBackupsSinceFullSource());
        }
        break;
      }
    }
  }
}
