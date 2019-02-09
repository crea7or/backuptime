// Document modified at : Thursday, May 13, 2010 9:18:41 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CEEventSystem.cpp: implementation of the CEEventSystem class.
#include "stdafx.h"
#include "event_system.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

EventSystem::EventSystem() : Event( TYPE_EVENT_SYSTEM )
{
  m_uintEvent = 0;
  m_csInfo = m_csItemName;
  m_boolReadOnly = TRUE;
}

EventSystem::~EventSystem()
{}

int EventSystem::GetImage()
{
  return ICON_EVENT_SYSTEM;
}

LPENTRY EventSystem::GetNewCopy()
{
  LPEVENTSYSTEM entryPtr = new EventSystem;
  *entryPtr = *this;
  return entryPtr;
}

BOOL EventSystem::Check( const EVENT_DATA* dataPtr, EVENT_RESULT& triggerResult )
{
  BOOL result = FALSE;
  return result;
}

BOOL EventSystem::GetListDispInfo( LVITEM* listItemPtr )
{
  BOOL result = FALSE;
  result = Event::GetListDispInfo( listItemPtr );
  if ( listItemPtr->mask & LVIF_IMAGE )
  {
    listItemPtr->iImage = GetImage();
  }
  return result;
}

void EventSystem::SetEvent( const UINT l_uintEvent )
{
  m_uintEvent = l_uintEvent;
}

UINT EventSystem::GetEvent()
{
  return m_uintEvent;
}
