// Document modified at : Monday, August 12, 2002 01:47:30 AM , by user : Pavel Sokolov , from computer : CREA7OR
// CEZEO Time Stamp AddIn. Document modified at : 14 Ноябрь 2001 г. 20:30:35 , by user : Paul Falcon , from computer : CREA7OR
#pragma once

class CECriticalSection
{
public:
  CECriticalSection()
  {
    ::InitializeCriticalSection( &m_cCriticalSection );
    m_boolInside = FALSE;
  };
  ~CECriticalSection()
  {
    if ( m_boolInside )
    {
      Exit();
    }
    ::DeleteCriticalSection( &m_cCriticalSection );
  };
  BOOL IsInside()
  {
    return m_boolInside;
  };
  void Enter()
  {
    ::EnterCriticalSection( &m_cCriticalSection );
    m_boolInside = TRUE;
  };
  void Exit()
  {
    ::LeaveCriticalSection( &m_cCriticalSection );
    m_boolInside = FALSE;
  };

private:

  CRITICAL_SECTION	m_cCriticalSection;
  BOOL	m_boolInside;
};
