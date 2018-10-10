// Document modified at : Sunday, January 12, 2003 01:55:24 AM , by user : Pavel Sokolov , from computer : CREA7OR
// CEEventsContainer.h: interface for the CEEventsContainer class.
#pragma once

#include "CEAbstractContainer.h"
#include "CEEventSystem.h"
#include "CEEventTime.h"

class CEEventsContainer : public CEAbstractContainer
{
public:
  CEEventsContainer();
  virtual ~CEEventsContainer();

  /*	LPENTRY AddNewEntry();
    BOOL EditEntry( LPENTRY lp_ceEntry );*/

  void Check( const LPTIME lp_mfcTime );
  virtual void SetColumnsWidth( LPELISTCTRL, int = 0 );
  void AddListCtrlColumns( CEListCtrl* lp_ceListCtrl, const BOOL l_boolTwoColumns = TRUE );

  virtual LPENTRY GetNew( const TYPE_ENTRY );

};

typedef CEEventsContainer* LPEVENTSCONTAINER;