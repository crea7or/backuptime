// Document modified at : Tuesday, April 27, 2010 1:27:02 AM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "event.h"
#include "actions_container.h"

class Schedule;

class Job
{
public:
  Job();
  ~Job();

  void StartActions();

  void SetThreadClass( CWinThread* lp_mfcThread );
  CWinThread* GetThreadClass();
  LPCWSTR GetScheduleName() const;
  const ActionsContainer* GetActions() const;
  void SetActive( const BOOL l_boolActive );
  BOOL GetActive();

  void SetSchedule( Schedule* schedulePtr );

  EVENT_RESULT* GetEventResult();

protected:

  EVENT_RESULT triggerResult;
  BOOL m_boolActive;
  CWinThread* mp_mfcWinThread;
  CString m_csName;
  ActionsContainer m_ceActionsContainer;

};

typedef Job* LPJOB;
