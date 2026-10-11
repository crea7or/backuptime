// Document modified at : Thursday, October 11, 2018 2:45:10 AM , by user : Pavel , from computer : CREA7OR
#pragma once

#include <memory>
#include <vector>

#include "language.h"

class LanguagesContainer
{
public:
  LanguagesContainer();
  ~LanguagesContainer();

  BOOL GetLanguagesList();
  BOOL GetNames( std::vector<CString>* lp_csaNames );
  BOOL ActivateLanguage( LPCWSTR lp_strLanguage );
  void PrintActiveLanguage();
  BOOL OnInitControls( const CWnd* lp_wndDlg, const LPDWORD lp_dwordData );
  BOOL OnInitWindow( CWnd* lp_wndDlg, const LPDWORD lp_dwordData );
  BOOL GetCombobox( const BYTE l_byteHigh, CComboBox* lp_mfcCombobox );
  BOOL GetString( const BYTE l_byteHigh, const BYTE l_byteLow, CString* lp_csResult );
  BOOL GetArray( const BYTE l_byteHigh, std::vector<CString>* lp_csResultArray );
  BOOL GetMenu( const BYTE l_byteHigh, CMenu* lp_cMenu );
  int ShowMenu( const BYTE l_byteHigh, const CWnd* lp_cWnd = NULL, const LPPOINT lp_stPoint = NULL );
  BOOL Question( LPCWSTR lp_strString );
  BOOL Question( const BYTE l_byteLow );
  BOOL Question( const BYTE l_byteLow, LPCWSTR lp_strString );
  BOOL Question( const BYTE l_byteLow, const DWORD l_dwordNumber );
  BOOL Warning( const BYTE l_byteLow );
  BOOL Warning( const BYTE l_byteLow, LPCWSTR lp_strString );
  BOOL Warning( const BYTE l_byteLow, const DWORD l_dwordNumber );
  BOOL Warning( LPCWSTR lp_strString );
  BOOL GetToolTip( const LPDWORD lp_dwordData, const DWORD l_dwordID, TOOLINFO*  lp_tiToolInfo );

private:

  LPLANGUAGE mp_ceLanguage;
  std::vector<std::unique_ptr<Language>> languages_;
};

typedef LanguagesContainer* LPLANGUAGESCONTAINER;
