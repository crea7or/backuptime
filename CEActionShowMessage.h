// Document modified at : Wednesday, November 20, 2002 11:00:31 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CEActionShowMessage.h: interface for the CEActionShowMessage class.
#pragma once

#include "CEAction.h"

class CEActionShowMessage : public CEAction
{
public:
  CEActionShowMessage();
  virtual ~CEActionShowMessage();

  CEActionShowMessage& operator=( const CEActionShowMessage& actionObject );
  CEActionShowMessage( const CEActionShowMessage &actionObject );

  LPENTRY GetNewCopy();

  BOOL StartAction();
  BOOL Edit( DWORD );

  virtual BOOL Serialize( CArchive* lp_mfcArchive );
  virtual bool Save( picojson::object& entryObject );
  virtual bool Load( picojson::object& entryObject );

};

typedef CEActionShowMessage* LPACTIONSHOWMESSAGE;
