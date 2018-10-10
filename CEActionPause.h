// Document modified at : Thursday, May 13, 2010 9:19:10 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CEActionPause.h: interface for the CEActionPause class.
#pragma once

#include "CEAction.h"

class CEActionPause : public CEAction
{
public:
  CEActionPause();
  virtual ~CEActionPause();

  CEActionPause& operator=( const CEActionPause& l_ceAction );
  CEActionPause( const CEActionPause &l_ceAction );

  virtual BOOL Serialize( CArchive* lp_mfcArchive );
  LPENTRY GetNewCopy();

  virtual BOOL StartAction();
  virtual BOOL Edit( DWORD );

  DWORD GetPause();
  void SetPause( DWORD );

protected:

  DWORD m_dwordMilliseconds;

};


typedef CEActionPause* LPACTIONPAUSE;