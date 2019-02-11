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
  m_boolActive = FALSE;
  mp_mfcWinThread = NULL;
}

Job::~Job()
{}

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
  m_boolActive = l_boolActive;
}

BOOL Job::GetActive()
{
  return m_boolActive;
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
  mp_mfcWinThread = lp_mfcThread;
}

CWinThread* Job::GetThreadClass()
{
  return mp_mfcWinThread;
}

EVENT_RESULT* Job::GetEventResult()
{
  return &triggerResult;
}
