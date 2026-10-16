// Document modified at : Wednesday, November 20, 2002 11:00:31 PM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "action.h"

class ActionShowMessage : public Action {
 public:

  ActionShowMessage();
  virtual ~ActionShowMessage();

  LPENTRY GetNewCopy();

  BOOL StartAction(const Job*);
  BOOL Edit(DWORD);

 protected:

  virtual void RequestMainWindow();
  virtual int DisplayMessage(LPCWSTR text);
};

typedef ActionShowMessage* LPACTIONSHOWMESSAGE;
