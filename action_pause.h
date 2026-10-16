// Document modified at : Thursday, May 13, 2010 9:19:10 PM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "action.h"

class ActionPause : public Action {
 public:

  ActionPause();
  virtual ~ActionPause();

  LPENTRY GetNewCopy();

  virtual BOOL StartAction(const Job*);
  virtual BOOL Edit(DWORD);

  DWORD GetPause();
  void SetPause(DWORD);

  virtual bool Save(picojson::object& entryObject);
  virtual bool Load(picojson::object& entryObject);

 protected:

  virtual void WaitInterval(DWORD milliseconds);

  DWORD m_dwordMilliseconds;
};

typedef ActionPause* LPACTIONPAUSE;
