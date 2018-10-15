// Document modified at : Thursday, May 13, 2010 9:18:41 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CEEventSystem.h: interface for the CEEventSystem class.
#pragma once

#include "CEImages.h"
#include "CEEvent.h"

class CEEventSystem : public CEEvent
{
public:
  CEEventSystem();
  virtual ~CEEventSystem();

  CEEventSystem& operator=( const CEEventSystem& l_ceTask );
  CEEventSystem( const CEEventSystem &l_ceTask );

  LPENTRY GetNewCopy();

  virtual BOOL Edit( DWORD = 0 )
  {
    return FALSE;
  };

  virtual BOOL GetListDispInfo( LVITEM* lp_mfcListItem );
  virtual int GetImage();

  virtual BOOL Check( const UINT l_uintMessage );
  virtual BOOL Check( const CTime* lp_mfcCheckTime );

  void SetEvent( const UINT );
  UINT GetEvent();

protected:

  UINT m_uintEvent;

};

typedef CEEventSystem* LPEVENTSYSTEM;
