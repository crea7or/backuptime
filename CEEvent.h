// Document modified at : Thursday, May 13, 2010 9:18:41 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CEEvent.h: interface for the CEEvent class.
#pragma once

#include "CEEntry.h"

class CEEvent : public  CEEntry
{
public:
  CEEvent( TYPE_ENTRY l_enType = TYPE_NULL );
  virtual ~CEEvent();

  CEEvent& operator=( const CEEvent& l_ceTask );
  CEEvent( const CEEvent &l_ceTask );

  LPENTRY GetNewCopy() = 0;
  BOOL GetListDispInfo( LVITEM* lp_mfcListItem );
  virtual int GetImage() = 0;

  virtual BOOL Check( const UINT l_uintMessage ) = 0;
  virtual BOOL Check( const CTime* lp_mfcCheckTime ) = 0;
};


typedef CEEvent* LPEVENT;
