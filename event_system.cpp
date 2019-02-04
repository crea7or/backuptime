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

EventSystem& EventSystem::operator=( const EventSystem & l_ceEvent )
{
  Event::operator =( l_ceEvent );
  return *this;
}

EventSystem::EventSystem( const EventSystem &l_ceEvent ) // copy
{
  *this = l_ceEvent;
}

int EventSystem::GetImage()
{
  return ICON_EVENT_SYSTEM;
}

LPENTRY EventSystem::GetNewCopy()
{
  LPEVENTSYSTEM lp_ceEntry = new EventSystem;
  *lp_ceEntry = *this;
  return lp_ceEntry;
}

BOOL EventSystem::GetListDispInfo( LVITEM* lp_mfcListItem )
{
  BOOL l_boolResult = FALSE;
  l_boolResult = Event::GetListDispInfo( lp_mfcListItem );
  if ( lp_mfcListItem->mask & LVIF_IMAGE )
  {
    lp_mfcListItem->iImage = GetImage();
  }
  return l_boolResult;
}

void EventSystem::SetEvent( const UINT l_uintEvent )
{
  m_uintEvent = l_uintEvent;
}

UINT EventSystem::GetEvent()
{
  return m_uintEvent;
}
