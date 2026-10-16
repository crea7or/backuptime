// Document modified at : Thursday, May 13, 2010 9:18:42 PM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "action.h"

class ActionPlaySound : public Action {
 public:

  ActionPlaySound();
  virtual ~ActionPlaySound();

  LPENTRY GetNewCopy();

  virtual BOOL StartAction(const Job*);
  virtual BOOL Edit(DWORD);

 protected:

  virtual BOOL PlayFile(LPCWSTR path, DWORD flags);
};

typedef ActionPlaySound* LPACTIONPLAYSOUND;
