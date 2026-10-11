// Document modified at : Tuesday, April 27, 2010 1:26:56 AM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"
#include "job.h"
#include "schedule.h"
#include "actions_container.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

Job::Job()
{
  active_ = false;

}

Job::~Job()
{
  if (thread_) {
    WaitForSingleObject(thread_->m_hThread, INFINITE);
  }
}

void Job::SetSchedule( Schedule* schedulePtr )
{
  m_ceActionsContainer = *schedulePtr->GetActions();
  m_csName = schedulePtr->GetAlias();
  triggerResult = schedulePtr->GetEventResult();
}

const ActionsContainer* Job::GetActions() const
{
  return &m_ceActionsContainer;
}

void Job::SetActive( const BOOL l_boolActive )
{
  active_.store(l_boolActive != FALSE);
}

BOOL Job::GetActive()
{
  return active_.load() ? TRUE : FALSE;
}

LPCWSTR Job::GetScheduleName() const
{
  return m_csName;
}

void Job::StartActions()
{
  m_ceActionsContainer.StartActions( this );
}

void Job::SetThreadClass( CWinThread* lp_mfcThread )
{
  thread_.reset(lp_mfcThread);
}

CWinThread* Job::GetThreadClass()
{
  return thread_.get();
}

EVENT_RESULT* Job::GetEventResult()
{
  return &triggerResult;
}
