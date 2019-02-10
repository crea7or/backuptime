// Document modified at : Thursday, May 13, 2010 9:19:10 PM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "action.h"

class ActionPause : public Action
{
public:
  ActionPause();
  virtual ~ActionPause();

  ActionPause& operator=( const ActionPause& actionObject );
  ActionPause( const ActionPause &actionObject );

  LPENTRY GetNewCopy();

  virtual BOOL StartAction();
  virtual BOOL Edit( DWORD );

  DWORD GetPause();
  void SetPause( DWORD );

  virtual BOOL Serialize( CArchive* mfcArchivePtr );
  virtual bool Save( picojson::object& entryObject );
  virtual bool Load( picojson::object& entryObject );

protected:

  DWORD m_dwordMilliseconds;

};


typedef ActionPause* LPACTIONPAUSE;
