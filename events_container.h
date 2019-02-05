// Document modified at : Sunday, January 12, 2003 01:55:24 AM , by user : Pavel Sokolov , from computer : CREA7OR
// CEEventsContainer.h: interface for the CEEventsContainer class.
#pragma once

#include "abstract_container.h"
#include "event_system.h"
#include "event_time.h"

class EventsContainer : public AbstractContainer
{
public:
  EventsContainer();
  virtual ~EventsContainer();

  void Check( const LPTIME lp_mfcTime );
  BOOL Check( const EVENT_DATA* dataPtr );

  virtual void SetColumnsWidth( LPELISTCTRL, int = 0 );
  void AddListCtrlColumns( CEListCtrl* llstCtrlPtr, const BOOL l_boolTwoColumns = TRUE );

  virtual LPENTRY GetNew( const TYPE_ENTRY );

};

typedef EventsContainer* LPEVENTSCONTAINER;
