// Document modified at : Thursday, May 13, 2010 9:18:41 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CEEvent.h: interface for the CEEvent class.
#pragma once

#include "entry.h"

class Event : public  Entry
{
public:
  Event( TYPE_ENTRY l_enType = TYPE_NULL );
  virtual ~Event();

  LPENTRY GetNewCopy() = 0;
  BOOL GetListDispInfo( LVITEM* lp_mfcListItem );
  virtual int GetImage() = 0;

  virtual BOOL Check( const WPARAM wParam, const LPARAM lParam )
  {
    return FALSE;
  }

  virtual BOOL Check( const CTime* lp_mfcCheckTime )
  {
    return FALSE;
  }
};

typedef Event* LPEVENT;
