#include "stdafx.h"

#include "logging.h"

namespace
{
void Add( TYPE_MESSAGE_ICON icon, LPCWSTR format, va_list arguments )
{
  CString text;
  text.FormatV( format, arguments );
  Core()->GetMessages()->AddMessage( text, icon );
}
}  // namespace

namespace Logging
{
  void Info( LPCWSTR format, ... )
  {
    va_list arguments;
    va_start( arguments, format );
    Add( MICON_INFO, format, arguments );
    va_end( arguments );
  }

  void Warning( LPCWSTR format, ... )
  {
    va_list arguments;
    va_start( arguments, format );
    Add( MICON_WARNING, format, arguments );
    va_end( arguments );
  }

  void Error( LPCWSTR format, ... )
  {
    va_list arguments;
    va_start( arguments, format );
    Add( MICON_ERROR, format, arguments );
    va_end( arguments );
  }

  bool DetailsEnabled()
  {
    return Core()->GetSystemSet()->includeCopiedFilesInLog != FALSE;
  }

  void Detail( LPCWSTR format, ... )
  {
    if ( !DetailsEnabled())
    {
      return;
    }
    va_list arguments;
    va_start( arguments, format );
    Add( MICON_INFO, format, arguments );
    va_end( arguments );
  }

  CString WindowsError( DWORD code )
  {
    CString text;
    LPWSTR buffer = NULL;
    const DWORD length = FormatMessageW( FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, NULL, code,
                                         MAKELANGID( LANG_NEUTRAL, SUBLANG_DEFAULT ), LPWSTR( &buffer ), 0, NULL );
    if ( length > 0 && buffer != NULL )
    {
      text = buffer;
      text.TrimRight( L"\r\n ." );
    }
    if ( buffer != NULL )
    {
      LocalFree( buffer );
    }
    CString withCode;
    if ( text.IsEmpty())
    {
      withCode.Format( L"error %lu", code );
    }
    else
    {
      withCode.Format( L"%s (error %lu)", text.GetString(), code );
    }
    return withCode;
  }

  CString LastWindowsError()
  {
    return WindowsError( GetLastError());
  }

  LPCWSTR YesNo( BOOL value )
  {
    return value ? L"yes" : L"no";
  }
}
