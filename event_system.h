// Document modified at : Thursday, May 13, 2010 9:18:41 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CEEventSystem.h: interface for the CEEventSystem class.
#pragma once

#include "images.h"
#include "event.h"

class EventSystem : public Event
{
public:
  EventSystem();
  virtual ~EventSystem();

  EventSystem& operator=( const EventSystem& l_ceTask );
  EventSystem( const EventSystem &l_ceTask );

  LPENTRY GetNewCopy();

  virtual BOOL Edit( DWORD = 0 )
  {
    return FALSE;
  };

  virtual BOOL GetListDispInfo( LVITEM* lp_mfcListItem );
  virtual int GetImage();

  void SetEvent( const UINT );
  UINT GetEvent();

protected:

  UINT m_uintEvent;

};

typedef EventSystem* LPEVENTSYSTEM;
