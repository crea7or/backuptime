// Document modified at : Thursday, December 25, 2008 1:24:14 AM , by user : Pavel Sokolov , from computer : CREA7OR
// file_error.cpp: implementation of the CEFileError class.
#include "stdafx.h"
#include "file_error.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

CEFileError::CEFileError( LPCWSTR lp_strFile, LPCWSTR lp_strFunc )
{
  CString l_csError, l_csTemp, l_csSystemError;
  // read the last error before any other call can overwrite it
  GetErrorString( &l_csSystemError );
  Core()->GetLanguage()->GetString( 0, 0x25, &l_csTemp );
  l_csError.Format( l_csTemp, lp_strFile, l_csSystemError.GetString());
  if ( lp_strFunc != NULL )
  {
    l_csError += L"Function: ";
    l_csError += lp_strFunc;

  }
  Core()->GetMessages()->AddMessage( l_csError, MICON_ERROR );
}

CEFileError::~CEFileError()
{}
