// Document modified at : Thursday, May 13, 2010 9:19:11 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CEActionExecute.h: interface for the CEActionExecute class.
#pragma once

#include "CEAction.h"

class CEActionExecute : public CEAction
{
public:
  CEActionExecute();
  virtual ~CEActionExecute();

  CEActionExecute& operator=( const CEActionExecute& actionObject );
  CEActionExecute( const CEActionExecute &actionObject );

  LPENTRY GetNewCopy();

  virtual BOOL StartAction();
  virtual BOOL Edit( DWORD );

  LPCTSTR GetArguments();
  void SetArguments( LPCTSTR );

  virtual BOOL Serialize( CArchive* lp_mfcArchive );
  virtual bool Save( picojson::object& entryObject );
  virtual bool Load( picojson::object& entryObject );

protected:

  CString m_csArguments;

};

typedef CEActionExecute* LPACTIONEXECUTE;