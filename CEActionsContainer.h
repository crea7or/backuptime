// Document modified at : Sunday, March 21, 2010 5:10:43 AM , by user : Pavel Sokolov , from computer : CREA7OR
// CEActionsContainer.h: interface for the CEActionsContainer class.
#pragma once

#include "abstract_container.h"
#include "CEActionCopy.h"
#include "CEActionExecute.h"
#include "CEActionShowMessage.h"
#include "CEActionPlaySound.h"
#include "CEActionDelete.h"
#include "CEAction7Zip.h"
#include "CEActionPause.h"
#include "CEActionPower.h"

class Schedule;

class CEActionsContainer : public AbstractContainer
{
public:
  CEActionsContainer();
  virtual ~CEActionsContainer();

  CEActionsContainer& operator=( const CEActionsContainer& actionObjectsContainer );
  CEActionsContainer( const CEActionsContainer &actionObjectsContainer );

  void MoveUpAction( const LPELISTCTRL llstCtrlPtr );

  void AddListCtrlColumns( CEListCtrl* llstCtrlPtr, const BOOL l_boolTwoColumns = TRUE );
  virtual void SetColumnsWidth( LPELISTCTRL, int = 0 );
  void StartActions( LPCTSTR lp_strName );
  virtual LPENTRY GetNew( const TYPE_ENTRY );

  DWORD m_dwordScheduleTime;
  DWORD m_dwordActionTime;
};

typedef CEActionsContainer* LPACTIONSCONTAINER;
