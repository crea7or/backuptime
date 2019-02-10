// Document modified at : Thursday, May 13, 2010 9:18:42 PM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "action.h"

class ActionPlaySound : public Action
{
public:
  ActionPlaySound();
  virtual ~ActionPlaySound();

  ActionPlaySound& operator=( const ActionPlaySound& actionObject );
  ActionPlaySound( const ActionPlaySound &actionObject );

  LPENTRY GetNewCopy();

  virtual BOOL StartAction();
  virtual BOOL Edit( DWORD );

};

typedef ActionPlaySound* LPACTIONPLAYSOUND;
