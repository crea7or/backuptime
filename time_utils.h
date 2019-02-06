#pragma once

#include <stddef.h>

namespace TimeUtils
{
  void UnixTimeToFileTime( __time64_t t, LPFILETIME pft )
  {
    uint64_t ll;
    ll = Int32x32To64( t, 10000000 ) + 116444736000000000;
    pft->dwLowDateTime = ( DWORD )ll;
    pft->dwHighDateTime = ll >> 32;
  }

  void UnixTimeToSystemTime( __time64_t t, LPSYSTEMTIME pst )
  {
    FILETIME ft;
    UnixTimeToFileTime( t, &ft );
    FileTimeToSystemTime( &ft, pst );
  }

  uint64_t SystemTimeToUnixTime( const SYSTEMTIME& st )
  {
    uint64_t time = 0;
    FILETIME ft;
    if ( SystemTimeToFileTime( &st, &ft ) )
    {
      // unpack to 64 bit value
      time = ( ( uint64_t )ft.dwHighDateTime << 32 ) | ft.dwLowDateTime;
      // nano seconds to seconds
      time /= 10000000;
    }
    return time;
  }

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
