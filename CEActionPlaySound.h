// Document modified at : Thursday, May 13, 2010 9:18:42 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CEActionPlaySound.h: interface for the CEActionPlaySound class.
#pragma once

#include "CEAction.h"

class CEActionPlaySound : public CEAction
{
public:
  CEActionPlaySound();
  virtual ~CEActionPlaySound();

  CEActionPlaySound& operator=( const CEActionPlaySound& l_ceAction );
  CEActionPlaySound( const CEActionPlaySound &l_ceAction );

  virtual BOOL Serialize( CArchive* lp_mfcArchive );
  LPENTRY GetNewCopy();

  virtual BOOL StartAction();
  virtual BOOL Edit( DWORD );


};

typedef CEActionPlaySound* LPACTIONPLAYSOUND;