// Document modified at : Sunday, December 01, 2002 05:16:07 AM , by user : Pavel Sokolov , from computer : CREA7OR
// CESchedulesContainer.h: interface for the CESchedulesContainer class.
#pragma once

#include "abstract_container.h"
#include "schedule.h"

class SchedulesContainer : public AbstractContainer
{
public:
  SchedulesContainer();
  virtual ~SchedulesContainer();

  void Check( const EVENT_DATA* dataPtr );
  void Check( const LPTIME lp_mfcTime );

  void AddListCtrlColumns( LPELISTCTRL llstCtrlPtr, const BOOL l_boolTwoColumns = TRUE );
  virtual void SetColumnsWidth( LPELISTCTRL, int = 0 );
  virtual LPENTRY GetNew( const TYPE_ENTRY );

  BOOL IsActive( const LPELISTCTRL );
};

typedef SchedulesContainer* LPSCHEDULESCONTAINER;
