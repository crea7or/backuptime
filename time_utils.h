#pragma once

#include <stddef.h>

namespace TimeUtils
{
  void UnixTimeToFileTime( __time64_t t, LPFILETIME pft );
  void UnixTimeToSystemTime( __time64_t t, LPSYSTEMTIME pst );
  uint64_t SystemTimeToUnixTime( const SYSTEMTIME& st );

  // CTime::Format for patterns typed by the user: a '%' that does not start a valid
  // conversion is kept literally instead of making the CRT end the process.
  CString FormatTime( const CTime& time, LPCWSTR pattern );

  /*
  void FileTimeToUnixTime( LPFILETIME pft, __time64_t t )
  {
    uint64_t ll;
    ll = Int32x32To64( t, 10000000 ) + 116444736000000000;
    pft->dwLowDateTime = ( DWORD )ll;
    pft->dwHighDateTime = ll >> 32;
  }

  void SystemTimeToUnixTime( LPSYSTEMTIME pst, __time64_t t )
  {
    FILETIME ft;
    UnixTimeToFileTime( t, &ft );
    FileTimeToSystemTime( &ft, pst );
  }
  */
}
