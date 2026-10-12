// Document modified at : Thursday, May 13, 2010 9:19:11 PM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "action.h"

class ActionExecute : public Action {
 public:

  ActionExecute();
  virtual ~ActionExecute();

  LPENTRY GetNewCopy();

  virtual BOOL StartAction(const Job*);
  virtual BOOL Edit(DWORD);

  LPCWSTR GetArguments();
  void SetArguments(LPCWSTR);

  virtual bool Save(picojson::object& entryObject);
  virtual bool Load(picojson::object& entryObject);

 protected:

  virtual HINSTANCE LaunchProcess();

  std::wstring m_csArguments;
};

typedef ActionExecute* LPACTIONEXECUTE;
