// Document modified at : Thursday, May 13, 2010 9:18:41 PM , by user : Pavel Sokolov , from computer : CREA7OR
// Event.h: interface for the Event class.
#pragma once

#include "entry.h"
#include "time_utils.h"

struct EVENT_DATA
{
  TYPE_ENTRY type;
  union
  {
    uint32_t compactTime;
    struct
    {
      UINT message;
      WPARAM wParam;
      LPARAM lParam;
    } MSG;
  } DATA;
};



class Event : public  Entry
{
public:
  Event( TYPE_ENTRY l_enType = TYPE_NULL );
  virtual ~Event();

  LPENTRY GetNewCopy() = 0;
  BOOL GetListDispInfo( LVITEM* lp_mfcListItem );
  virtual int GetImage() = 0;

  virtual BOOL Check( const CTime* )
  {
    return FALSE;
  }

  virtual BOOL Check( const EVENT_DATA* )
  {
    return FALSE;
  }

};

typedef Event* LPEVENT;
