// Document modified at : Tuesday, September 17, 2002 10:00:33 PM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"
#include "error.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

CEError::CEError()
{}

CEError::~CEError()
{}

void CEError::ShowError( DWORD l_dwordError )
{
  CString l_csError;
  if ( l_dwordError == 0xFFFFFFFF )
  {
    GetErrorString( &l_csError );
  }
  else
  {
    Core()->GetLanguage()->GetString( HIBYTE( l_dwordError ), LOBYTE( l_dwordError ), &l_csError );
  }
  if ( !l_csError.IsEmpty())
  {
    Core()->GetMessages()->AddMessage( l_csError, MICON_ERROR );
  }
}

void CEError::GetErrorString( LPSTRING lp_csString )
{
  DWORD l_dwordError = GetLastError();
  TCHAR l_strMsgBuf[ 1024 ];
  if ( FormatMessage( FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, NULL, l_dwordError, MAKELANGID( LANG_NEUTRAL, SUBLANG_DEFAULT ), l_strMsgBuf, _countof( l_strMsgBuf ), NULL ) > 0 )
  {
    *lp_csString = l_strMsgBuf;
  }
  else
  {
    // the buffer is left uninitialized when there is no system message for the code
    lp_csString->Format( _T( "Error code %u" ), l_dwordError );
  }
}
