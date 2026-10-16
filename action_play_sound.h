// Document modified at : Thursday, May 13, 2010 9:18:42 PM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "action.h"

class ActionPlaySound : public Action {
 public:

  ActionPlaySound();
  ~ActionPlaySound() override;

  EntryPointer GetNewCopy() override;

  BOOL StartAction(const Job*) override;
  BOOL Edit(DWORD) override;

 protected:

  virtual BOOL PlayFile(LPCWSTR path, DWORD flags);
};

using ActionPlaySoundPointer = ActionPlaySound*;
