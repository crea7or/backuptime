// Document modified at : Thursday, March 25, 2010 2:01:58 AM , by user : Pavel Sokolov , from computer : CREA7OR
// CELanguagesContainer.h: interface for the CELanguagesContainer class.
#pragma once

#include "CELanguage.h"
#include <vector>
#include <string>

class CELanguagesContainer
{
public:
  CELanguagesContainer();
  ~CELanguagesContainer();

  BOOL GetLanguagesList();
  BOOL GetNames( CStringArray* lp_csaNames );
  BOOL ActivateLanguage( LPCTSTR lp_strLanguage );
  void PrintActiveLanguage();
  BOOL OnInitControls( const CWnd* lp_wndDlg, const LPDWORD lp_dwordData );
  BOOL OnInitWindow( CWnd* lp_wndDlg, const LPDWORD lp_dwordData );

  BOOL GetCombobox( const BYTE l_byteHigh, CComboBox* lp_mfcCombobox );
  BOOL GetString( const BYTE l_byteHigh, const BYTE l_byteLow, CString* lp_csResult );
  BOOL GetArray( const BYTE l_byteHigh, CStringArray* lp_csResultArray );
  BOOL GetMenu( const BYTE l_byteHigh, CMenu* lp_cMenu );

  int ShowMenu( const BYTE l_byteHigh, const CWnd* lp_cWnd = NULL, const LPPOINT lp_stPoint = NULL );

  BOOL Question( LPCTSTR lp_strString );
  BOOL Question( const BYTE l_byteLow );
  BOOL Question( const BYTE l_byteLow, LPCTSTR lp_strString );
  BOOL Question( const BYTE l_byteLow, const DWORD l_dwordNumber );
  BOOL Warning( const BYTE l_byteLow );
  BOOL Warning( const BYTE l_byteLow, LPCTSTR lp_strString );
  BOOL Warning( const BYTE l_byteLow, const DWORD l_dwordNumber );
  BOOL Warning( LPCTSTR lp_strString );

  BOOL GetToolTip( const LPDWORD lp_dwordData, const DWORD l_dwordID, TOOLINFO*  lp_tiToolInfo );

private:

  LPLANGUAGE mp_ceLanguage;
  CEOArray < LPLANGUAGE > m_caLanguages;

};

typedef CELanguagesContainer* LPLANGUAGESCONTAINER;