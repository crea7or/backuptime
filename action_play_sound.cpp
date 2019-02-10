// Document modified at : Thursday, May 13, 2010 9:18:40 PM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"
#include "action_play_sound.h"
#include "action_play_sound_dialog.h"
#include <Mmsystem.h>

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

ActionPlaySound::ActionPlaySound() : Action( TYPE_ACTION_PLAYSOUND )
{}

ActionPlaySound::~ActionPlaySound()
{}

ActionPlaySound& ActionPlaySound::operator=( const ActionPlaySound & actionObject )
{
  Entry::operator =( actionObject );
  return *this;
}

ActionPlaySound::ActionPlaySound( const ActionPlaySound &actionObject ) // copy
{
  *this = actionObject;
}

LPENTRY ActionPlaySound::GetNewCopy()
{
  LPACTIONPLAYSOUND entryPtr = new ActionPlaySound;
  *entryPtr = *this;
  return entryPtr;
}

BOOL ActionPlaySound::StartAction()
{
  BOOL result = FALSE;
  PlaySound( m_csInfo, NULL, SND_ASYNC | SND_FILENAME );
  result = TRUE;
  return result;
}

BOOL ActionPlaySound::Edit( DWORD )
{
  BOOL result = FALSE;
  ActionPlaySoundDialog l_mfcDialog( this );
  if ( l_mfcDialog.DoModal() == IDOK )
  {
    result = TRUE;
  }
  return result;
}
