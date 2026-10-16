// Document modified at : Thursday, May 13, 2010 9:18:40 PM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"

#include "action_play_sound.h"

#include <Mmsystem.h>


#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

ActionPlaySound::ActionPlaySound() : Action(TYPE_ACTION_PLAYSOUND) {
}

ActionPlaySound::~ActionPlaySound() {
}

EntryPointer ActionPlaySound::GetNewCopy() {
  ActionPlaySoundPointer entry = new ActionPlaySound;
  *entry = *this;
  return entry;
}

BOOL ActionPlaySound::StartAction(const Job*) {
  return PlayFile(info_, SND_ASYNC | SND_FILENAME);
}
