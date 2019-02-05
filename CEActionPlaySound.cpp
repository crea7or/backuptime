// Document modified at : Thursday, May 13, 2010 9:18:40 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CEActionPlaySound.cpp: implementation of the CEActionPlaySound class.
#include "stdafx.h"
#include "CEActionPlaySound.h"
#include "CEActionPlaySoundDlg.h"
#include <Mmsystem.h>

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

CEActionPlaySound::CEActionPlaySound() : Action( TYPE_ACTION_PLAYSOUND )
{}

CEActionPlaySound::~CEActionPlaySound()
{}

CEActionPlaySound& CEActionPlaySound::operator=( const CEActionPlaySound & actionObject )
{
  Entry::operator =( actionObject );
  return *this;
}

CEActionPlaySound::CEActionPlaySound( const CEActionPlaySound &actionObject ) // copy
{
  *this = actionObject;
}

LPENTRY CEActionPlaySound::GetNewCopy()
{
  LPACTIONPLAYSOUND entryPtr = new CEActionPlaySound;
  *entryPtr = *this;
  return entryPtr;
}

BOOL CEActionPlaySound::StartAction()
{
  BOOL result = FALSE;
  PlaySound( m_csInfo, NULL, SND_ASYNC | SND_FILENAME );
  result = TRUE;
  return result;
}

BOOL CEActionPlaySound::Edit( DWORD )
{
  BOOL result = FALSE;
  CEActionPlaySoundDlg l_mfcDialog( this );
  if ( l_mfcDialog.DoModal() == IDOK )
  {
    result = TRUE;
  }
  return result;
}
