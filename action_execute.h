// Document modified at : Thursday, May 13, 2010 9:19:11 PM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "action.h"

class ActionExecute : public Action {
 public:

  ActionExecute();
  ~ActionExecute() override;

  EntryPointer GetNewCopy() override;

  BOOL StartAction(const Job*) override;
  BOOL Edit(DWORD) override;

  LPCWSTR GetArguments();
  void SetArguments(LPCWSTR);

  bool Save(picojson::object& entry_object) override;
  bool Load(picojson::object& entry_object) override;

 protected:

  virtual HINSTANCE LaunchProcess();

  std::wstring arguments_;
};

using ActionExecutePointer = ActionExecute*;
