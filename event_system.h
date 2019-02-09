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

  LPENTRY GetNewCopy();
  virtual BOOL Check( const EVENT_DATA* dataPtr, EVENT_RESULT& triggerResult );
  virtual BOOL Edit( DWORD = 0 )
  {
    return FALSE;
  };

  virtual BOOL GetListDispInfo( LVITEM* listItemPtr );
  virtual int GetImage();

  void SetEvent( const UINT );
  UINT GetEvent();

protected:

  UINT m_uintEvent;

};

typedef EventSystem* LPEVENTSYSTEM;
