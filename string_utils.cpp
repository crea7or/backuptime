#include "stdafx.h"
#include "string_utils.h"

namespace StringUtils
{
  std::string ToUtf8( const std::wstring &wstr )
  {
    if ( wstr.empty()) return std::string();
    int size_needed = WideCharToMultiByte( CP_UTF8, 0, &wstr[ 0 ], (int) wstr.size(), NULL, 0, NULL, NULL );
    std::string strTo( size_needed, 0 );
    WideCharToMultiByte( CP_UTF8, 0, &wstr[ 0 ], (int) wstr.size(), &strTo[ 0 ], size_needed, NULL, NULL );
    return strTo;
  }

  std::string ToUtf8( const wchar_t* wstr )
  {
    return ToUtf8( std::wstring( wstr ));
  }

  std::wstring FromUtf8( const std::string &str )
  {
    if ( str.empty()) return std::wstring();
    int size_needed = MultiByteToWideChar( CP_UTF8, 0, &str[ 0 ], (int) str.size(), NULL, 0 );
    std::wstring wstrTo( size_needed, 0 );
    MultiByteToWideChar( CP_UTF8, 0, &str[ 0 ], (int) str.size(), &wstrTo[ 0 ], size_needed );
    return wstrTo;
  }

  std::string EscapeAsciiString( const std::string& toEscape )
  {
    std::string result;
    char buffer[ INTERNET_MAX_URL_LENGTH + 1 ];
    DWORD bufferSize = INTERNET_MAX_URL_LENGTH;
    if ( UrlEscapeA( toEscape.c_str(), buffer, &bufferSize, 0 ) == S_OK && bufferSize > 0 )
    {
      result.assign( buffer, bufferSize );
    }
    return result;
  }

  std::wstring EscapeWideString( const std::wstring& toEscape )
  {
    std::wstring result;
    wchar_t buffer[ INTERNET_MAX_URL_LENGTH + 1 ];
    DWORD bufferSize = INTERNET_MAX_URL_LENGTH;
    if ( UrlEscapeW( toEscape.c_str(), buffer, &bufferSize, 0 ) == S_OK && bufferSize > 0 )
    {
      result.assign( buffer, bufferSize );
    }
    return result;
  }

  bool CompareNoCase( const std::wstring& first, const std::wstring& second )
  {
    std::wstring firstLow( first );
    CharLower( &firstLow[ 0 ] );
    std::wstring secondLow( second );
    CharLower( &secondLow[ 0 ] );
    return firstLow == secondLow;
  }
}