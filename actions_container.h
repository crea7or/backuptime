// Document modified at : Sunday, March 21, 2010 5:10:43 AM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "abstract_container.h"
#include "action_copy.h"
#include "action_execute.h"
#include "action_show_message.h"
#include "action_play_sound.h"
#include "action_delete.h"
#include "action_7zip.h"
#include "action_pause.h"
#include "action_power.h"
#include "action_sync.h"

class Job;
class Schedule;

class ActionsContainer : public AbstractContainer
{
public:
  ActionsContainer();
  virtual ~ActionsContainer();

  ActionsContainer& operator=( const ActionsContainer& actionObjectsContainer );
  ActionsContainer( const ActionsContainer &actionObjectsContainer );

  void MoveUpAction( const LPELISTCTRL listCtrlPtr );

  void AddListCtrlColumns( CEListCtrl* listCtrlPtr, const BOOL twoColumns = TRUE );
  virtual void SetColumnsWidth( LPELISTCTRL, int = 0 );
  void StartActions( const Job* jobPtr );
  virtual LPENTRY GetNew( const TYPE_ENTRY );

  DWORD m_dwordScheduleTime;
  DWORD m_dwordActionTime;
};

typedef ActionsContainer* LPACTIONSCONTAINER;
