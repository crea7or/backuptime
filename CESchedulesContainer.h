// Document modified at : Sunday, December 01, 2002 05:16:07 AM , by user : Pavel Sokolov , from computer : CREA7OR
// CESchedulesContainer.h: interface for the CESchedulesContainer class.
#pragma once

#include "CEAbstractContainer.h"
#include "CESchedule.h"

class CESchedulesContainer : public CEAbstractContainer
{
public:
  CESchedulesContainer();
  virtual ~CESchedulesContainer();

  //	LPENTRY AddNewEntry();
  //	BOOL EditEntry( LPENTRY lp_ceEntry );

  void Check( const LPTIME lp_mfcTime );

  void AddListCtrlColumns( CEListCtrl* lp_ceListCtrl, const BOOL l_boolTwoColumns = TRUE );
  virtual void SetColumnsWidth( LPELISTCTRL, int = 0 );
  BOOL IsActive( const LPELISTCTRL );
  virtual LPENTRY GetNew( const TYPE_ENTRY );

};

typedef CESchedulesContainer* LPSCHEDULESCONTAINER;