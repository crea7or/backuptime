// Document modified at : Tuesday, April 27, 2010 1:27:02 AM , by user : Pavel Sokolov , from computer : CREA7OR
// CEWork.h: interface for the CEWork class.
#pragma once

class CEWork
{
public:
  CEWork();
  ~CEWork();

  void StartActions();

  void SetActions( const LPACTIONSCONTAINER lp_ceActionsContainer );
  void SetName( LPCTSTR lp_strName );
  void SetThreadClass( CWinThread* lp_mfcThread );
  CWinThread* GetThreadClass();
  LPCTSTR GetName();
  LPACTIONSCONTAINER GetActions();
  void SetActive( const BOOL l_boolActive );
  BOOL GetActive();

protected:

  BOOL m_boolActive;
  CWinThread* mp_mfcWinThread;
  CString m_csName;
  CEActionsContainer m_ceActionsContainer;

};


typedef CEWork* LPWORK;
