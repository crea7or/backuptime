// Document modified at : Thursday, May 13, 2010 9:19:11 PM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "action.h"

class ActionExecute : public Action
{
public:
  ActionExecute();
  virtual ~ActionExecute();

  ActionExecute& operator=( const ActionExecute& actionObject );
  ActionExecute( const ActionExecute &actionObject );

  LPENTRY GetNewCopy();

  virtual BOOL StartAction();
  virtual BOOL Edit( DWORD );

  LPCTSTR GetArguments();
  void SetArguments( LPCTSTR );

  virtual BOOL Serialize( CArchive* mfcArchivePtr );
  virtual bool Save( picojson::object& entryObject );
  virtual bool Load( picojson::object& entryObject );

protected:

  CString m_csArguments;

};

typedef ActionExecute* LPACTIONEXECUTE;
