// Document modified at : Wednesday, November 20, 2002 11:00:31 PM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "action.h"

class ActionShowMessage : public Action
{
public:
  ActionShowMessage();
  virtual ~ActionShowMessage();

  ActionShowMessage& operator=( const ActionShowMessage& actionObject );
  ActionShowMessage( const ActionShowMessage &actionObject );

  LPENTRY GetNewCopy();

  BOOL StartAction();
  BOOL Edit( DWORD );
};

typedef ActionShowMessage* LPACTIONSHOWMESSAGE;
