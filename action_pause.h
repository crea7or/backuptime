// Document modified at : Thursday, May 13, 2010 9:19:10 PM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "action.h"

class ActionPause : public Action {
 public:

  ActionPause();
  ~ActionPause() override;

  EntryPointer GetNewCopy() override;

  BOOL StartAction(const Job*) override;
  BOOL Edit(DWORD) override;

  DWORD GetPause();
  void SetPause(DWORD);

  bool Save(picojson::object& entry_object) override;
  bool Load(picojson::object& entry_object) override;

 protected:

  virtual void WaitInterval(DWORD milliseconds);

  DWORD milliseconds_;
};

using ActionPausePointer = ActionPause*;
