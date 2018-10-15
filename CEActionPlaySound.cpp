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

CEActionPlaySound::CEActionPlaySound() : CEAction( TYPE_ACTION_PLAYSOUND )
{}

CEActionPlaySound::~CEActionPlaySound()
{}

CEActionPlaySound& CEActionPlaySound::operator=( const CEActionPlaySound & actionObject )
{
  CEEntry::operator =( actionObject );
  return *this;
}

CEActionPlaySound::CEActionPlaySound( const CEActionPlaySound &actionObject ) // copy
{
  *this = actionObject;
}

BOOL CEActionPlaySound::Serialize( CArchive* lp_mfcArchive )
{
  BOOL l_boolResult = TRUE;
  l_boolResult = CEEntry::Serialize( lp_mfcArchive );
  return l_boolResult;
}

LPENTRY CEActionPlaySound::GetNewCopy()
{
  LPACTIONPLAYSOUND lp_ceEntry = new CEActionPlaySound;
  *lp_ceEntry = *this;
  return lp_ceEntry;
}

BOOL CEActionPlaySound::StartAction()
{
  BOOL l_boolResult = FALSE;
  PlaySound( m_csInfo, NULL, SND_ASYNC | SND_FILENAME );
  l_boolResult = TRUE;
  return l_boolResult;
}

BOOL CEActionPlaySound::Edit( DWORD )
{
  BOOL l_boolResult = FALSE;
  CEActionPlaySoundDlg l_mfcDialog( this );
  if ( l_mfcDialog.DoModal() == IDOK )
  {
    l_boolResult = TRUE;
  }
  return l_boolResult;
}
