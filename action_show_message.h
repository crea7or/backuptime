// Document modified at : Wednesday, November 20, 2002 11:00:31 PM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "action.h"

class ActionShowMessage : public Action {
 public:

  ActionShowMessage();
  ~ActionShowMessage() override;

  EntryPointer GetNewCopy() override;

  BOOL StartAction(const Job*) override;
  BOOL Edit(DWORD) override;

 protected:

  virtual void RequestMainWindow();
  virtual int DisplayMessage(LPCWSTR text);
};

using ActionShowMessagePointer = ActionShowMessage*;
