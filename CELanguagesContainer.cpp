// Document modified at : Thursday, March 25, 2010 2:04:20 AM , by user : Pavel Sokolov , from computer : CREA7OR
// CELanguagesContainer.cpp: implementation of the CELanguagesContainer class.
#include "stdafx.h"
#include "CELanguagesContainer.h"
#include "CEFile.h"


#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

CELanguagesContainer::CELanguagesContainer()
{
  mp_ceLanguage = NULL;
}

CELanguagesContainer::~CELanguagesContainer()
{}

/*LPLANGUAGE CELanguagesContainer::GetLanguage()
{
  return mp_ceLanguage;
}*/

BOOL CELanguagesContainer::GetLanguagesList()
{
  BOOL l_boolResult = FALSE;
  CString l_csPath;
  CStringArray l_csaLNGfilesArray;
  LPLANGUAGE lp_ceLanguage;
  m_caLanguages.SelfRemoveAll();
  CEFile::GetFilesByMask( &l_csaLNGfilesArray, _T( "Languages\\*.language" ));
  CEFile l_ceLngFile;
  for ( int l_intIter = 0; l_intIter < l_csaLNGfilesArray.GetSize(); l_intIter++ )
  {
    CEFile::GetCurrentFolder( &l_csPath );
    CEHelper::CompleteSlash( &l_csPath );
    l_csPath += _T( "Languages\\" );
    l_csPath += l_csaLNGfilesArray.GetAt( l_intIter );
    //		CEFile::NormalizingPath( &l_csPath );
    lp_ceLanguage = new CELanguage( l_csPath );
    if ( lp_ceLanguage->LoadLanguage())
    {
      m_caLanguages.Add( lp_ceLanguage );
      lp_ceLanguage->UnloadLanguage();
      l_boolResult = TRUE;
    }
    else
    {
      delete lp_ceLanguage;
    }
  }
  return l_boolResult;
}

BOOL CELanguagesContainer::GetNames( CStringArray* lp_csaNames )
{
  BOOL l_boolResult = FALSE;
  lp_csaNames->RemoveAll();
  LPLANGUAGE lp_ceLanguage;
  for ( int l_intIter = 0; l_intIter < m_caLanguages.GetSize(); l_intIter++ )
  {
    lp_ceLanguage = m_caLanguages.GetAt( l_intIter );
    lp_csaNames->Add( lp_ceLanguage->GetName());
    l_boolResult = TRUE;
  }
  return l_boolResult;
}


BOOL CELanguagesContainer::ActivateLanguage( LPCTSTR l_strLanguageName )
{
  BOOL l_boolResult = FALSE;
  LPLANGUAGE lp_ceLanguage;
  for ( int l_intIter = 0; l_intIter < m_caLanguages.GetSize(); l_intIter++ )
  {
    lp_ceLanguage = m_caLanguages.GetAt( l_intIter );
    if ( lp_ceLanguage->GetName().CompareNoCase( l_strLanguageName ) == 0 )
    {
      mp_ceLanguage = lp_ceLanguage;
      l_boolResult = mp_ceLanguage->LoadLanguage();
      break;
    }
  }
  //		PrintActiveLanguage();
  return l_boolResult;
}

void CELanguagesContainer::PrintActiveLanguage()
{
  CString l_csString;
  GetString( 0, 0, &l_csString );
  Core()->GetMessages()->AddMessage( l_csString );
}

BOOL CELanguagesContainer::OnInitControls( const CWnd* lp_wndDlg, const LPDWORD lp_dwordData )
{
  CWnd* lp_wndCtrl;
  CString l_csString;
  BYTE l_byteConuter = 0;
  DWORD l_dwordData;
  while ( lp_dwordData[ l_byteConuter ] > 0 )
  {
    l_dwordData = lp_dwordData[ l_byteConuter ];
    if ( !mp_ceLanguage->GetString( HIBYTE( l_dwordData ), LOBYTE( l_dwordData ), &l_csString ))
    {
      return FALSE;
    }
    lp_wndCtrl = lp_wndDlg->GetDlgItem( lp_dwordData[ l_byteConuter + 1 ] );
    lp_wndCtrl->SetWindowText( l_csString );
    l_byteConuter += 2;
  };
  return TRUE;
}

BOOL CELanguagesContainer::OnInitWindow( CWnd* lp_wndDlg, const LPDWORD lp_dwordData )
{
  DWORD l_dwordData;
  CString l_csString;
  if ( OnInitControls( lp_wndDlg, lp_dwordData ))
  {
    l_dwordData = lp_dwordData[ 0 ];
    if ( mp_ceLanguage->GetString( HIBYTE( l_dwordData ), 0xFF, &l_csString ))
    {
      lp_wndDlg->SetWindowText( l_csString );
      return TRUE;
    }
  }
  return FALSE;
}

BOOL CELanguagesContainer::GetString( const BYTE l_byteHigh, const BYTE l_byteLow, CString* lp_csResult )
{
  return mp_ceLanguage->GetString( l_byteHigh, l_byteLow, lp_csResult );
}

BOOL CELanguagesContainer::GetCombobox( const BYTE l_byteHigh, CComboBox* lp_mfcCombobox )
{
  BOOL l_boolResult = FALSE;
  CStringArray l_csArr;

  l_boolResult = mp_ceLanguage->GetArray( l_byteHigh, NULL, &l_csArr );
  if ( l_boolResult && l_csArr.GetSize() > 0 )
  {
    int l_intSize = l_csArr.GetSize();
    for ( int l_intInd = 0; l_intInd < l_intSize; l_intInd++ )
    {
      lp_mfcCombobox->AddString( l_csArr.GetAt( l_intInd ));
    }
  }
  return l_boolResult;
}


BOOL  CELanguagesContainer::GetArray( const BYTE l_byteHigh, CStringArray* lp_csResultArray )
{
  return mp_ceLanguage->GetArray( l_byteHigh, NULL, lp_csResultArray );
}

BOOL CELanguagesContainer::GetMenu( const BYTE l_byteHigh, CMenu* lp_cMenu )
{
  return mp_ceLanguage->GetArray( l_byteHigh, lp_cMenu, NULL );
}

BOOL CELanguagesContainer::GetToolTip( const LPDWORD lp_dwordData, const DWORD l_dwordID, TOOLINFO*  lp_tiToolInfo )
{
  BOOL l_boolResult = FALSE;
  CString l_csString;
  BYTE l_byteConuter = 0;
  DWORD l_dwordData, l_dwordControl;
  while ( lp_dwordData[ l_byteConuter ] > 0 )
  {
    l_dwordData = lp_dwordData[ l_byteConuter ];
    l_dwordControl = lp_dwordData[ l_byteConuter + 1 ];
    if ( l_dwordControl == l_dwordID )
    {
      if ( mp_ceLanguage->GetString( HIBYTE( l_dwordData ), LOBYTE( l_dwordData ), &l_csString ))
      {
        lp_tiToolInfo->lpszText = LPTSTR( malloc(( l_csString.GetLength() * sizeof( TCHAR )) + sizeof( TCHAR )));
        memset( lp_tiToolInfo->lpszText, 0, ( l_csString.GetLength() * sizeof( TCHAR )) + sizeof( TCHAR ));
        memcpy( lp_tiToolInfo->lpszText, LPCTSTR( l_csString ), l_csString.GetLength() * sizeof( TCHAR ));
        l_boolResult = TRUE;
      }
      break;
    }
    l_byteConuter += 2;
  };
  return l_boolResult;
}

int CELanguagesContainer::ShowMenu( const BYTE l_byteHigh, const CWnd* lp_cWnd, const LPPOINT lp_stPoint )
{
  int l_intSelected = 0;
  HMENU l_hMenu;
  CMenu l_cMenu;
  l_hMenu = CreatePopupMenu();
  l_cMenu.Attach( l_hMenu );
  if ( GetMenu( l_byteHigh, &l_cMenu ))
  {
    if ( lp_cWnd == NULL )
    {
      lp_cWnd = AfxGetMainWnd();
    }
    POINT l_xyPoint;
    GetCursorPos( &l_xyPoint );
    SetForegroundWindow( lp_cWnd->m_hWnd );
    UpdateWindow( lp_cWnd->m_hWnd );
    if ( lp_stPoint != 0 )
    {
      l_xyPoint.x = lp_stPoint->x;
      l_xyPoint.y = lp_stPoint->y;
    }
    l_intSelected = TrackPopupMenuEx( l_hMenu, TPM_LEFTALIGN | TPM_TOPALIGN | TPM_RETURNCMD, l_xyPoint.x, l_xyPoint.y, lp_cWnd->m_hWnd, NULL );
  }
  l_cMenu.Detach();
  DestroyMenu( l_hMenu );
  return l_intSelected;
}

BOOL CELanguagesContainer::Question( const BYTE l_byteLow )
{
  CString l_csString;
  mp_ceLanguage->GetString( 1, l_byteLow, &l_csString );
  return Question( l_csString );
}

BOOL CELanguagesContainer::Question( const BYTE l_byteLow, LPCTSTR lp_strString )
{
  CString l_csString, l_csTemp;
  mp_ceLanguage->GetString( 1, l_byteLow, &l_csTemp );
  l_csString.Format( l_csTemp, lp_strString );
  return Question( l_csString );
}

BOOL CELanguagesContainer::Question( const BYTE l_byteLow, const DWORD l_dwordNumber )
{
  CString l_csString, l_csTemp;
  mp_ceLanguage->GetString( 1, l_byteLow, &l_csTemp );
  l_csString.Format( l_csTemp, l_dwordNumber );
  return Question( l_csString );
}

BOOL CELanguagesContainer::Question( LPCTSTR lp_strString )
{
  if ( AfxMessageBox( lp_strString, MB_YESNO ) == IDYES )
  {
    return TRUE;
  }
  return FALSE;
}

BOOL CELanguagesContainer::Warning( const BYTE l_byteLow )
{
  CString l_csString;
  mp_ceLanguage->GetString( 0, l_byteLow, &l_csString );
  return Warning( l_csString );
}
/*
BOOL CELanguagesContainer::Warning( BYTE l_byteHigh , BYTE l_byteLow )
{
  CString l_csString;
  mp_ceLanguage->GetString( l_byteHigh , l_byteLow , &l_csString );
  return Warning( l_csString );
}
*/
BOOL CELanguagesContainer::Warning( const BYTE l_byteLow, LPCTSTR lp_strString )
{
  CString l_csString, l_csTemp;
  mp_ceLanguage->GetString( 0, l_byteLow, &l_csTemp );
  l_csString.Format( l_csTemp, lp_strString );
  return Warning( l_csString );
}

BOOL CELanguagesContainer::Warning( const BYTE l_byteLow, const DWORD l_dwordNumber )
{
  CString l_csString, l_csTemp;
  mp_ceLanguage->GetString( 0, l_byteLow, &l_csTemp );
  l_csString.Format( l_csTemp, l_dwordNumber );
  return Warning( l_csString );
}

BOOL CELanguagesContainer::Warning( LPCTSTR lp_strString )
{
  AfxMessageBox( lp_strString );
  return TRUE;
}