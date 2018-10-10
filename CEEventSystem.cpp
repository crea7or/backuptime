// Document modified at : Thursday, May 13, 2010 9:18:41 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CEEventSystem.cpp: implementation of the CEEventSystem class.
#include "stdafx.h"
#include "CEEventSystem.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

CEEventSystem::CEEventSystem() : CEEvent( TYPE_EVENT_SYSTEM )
{
  m_uintEvent = 0;
  m_csInfo = m_csItemName;
  m_boolReadOnly = TRUE;
}

CEEventSystem::~CEEventSystem()
{}

CEEventSystem& CEEventSystem::operator=( const CEEventSystem & l_ceEvent )
{
  CEEvent::operator =( l_ceEvent );
  return *this;
}

CEEventSystem::CEEventSystem( const CEEventSystem &l_ceEvent ) // copy
{
  *this = l_ceEvent;
}

int CEEventSystem::GetImage()
{
  return ICON_EVENT_SYSTEM;
}



LPENTRY CEEventSystem::GetNewCopy()
{
  LPEVENTSYSTEM lp_ceEntry = new CEEventSystem;
  *lp_ceEntry = *this;
  return lp_ceEntry;
}

BOOL CEEventSystem::GetListDispInfo( LVITEM* lp_mfcListItem )
{
  BOOL l_boolResult = FALSE;
  l_boolResult = CEEvent::GetListDispInfo( lp_mfcListItem );
  if ( lp_mfcListItem->mask & LVIF_IMAGE )
  {
    lp_mfcListItem->iImage = GetImage();
  }
  return l_boolResult;
}

BOOL CEEventSystem::Check( const UINT /*l_uintMessage*/ )
{
  return FALSE;
}

BOOL CEEventSystem::Check( const CTime* )
{
  return FALSE;
}

void CEEventSystem::SetEvent( const UINT l_uintEvent )
{
  m_uintEvent = l_uintEvent;
}

UINT CEEventSystem::GetEvent()
{
  return m_uintEvent;
}