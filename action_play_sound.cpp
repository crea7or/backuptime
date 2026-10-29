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

LPENTRY ActionPlaySound::GetNewCopy()
{
  LPACTIONPLAYSOUND entryPtr = new ActionPlaySound;
  *entryPtr = *this;
  return entryPtr;
}

BOOL ActionPlaySound::StartAction( const Job* )
{
  // a missing file would otherwise play the default system sound and count as success
  if ( !CEFile::IsAccessible( info ))
  {
    return FALSE;
  }
  return PlaySound( info, NULL, SND_ASYNC | SND_FILENAME | SND_NODEFAULT );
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
