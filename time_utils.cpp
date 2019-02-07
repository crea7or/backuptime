#include "stdafx.h"
#include "time_utils.h"

namespace TimeUtils
{
  void UnixTimeToFileTime( __time64_t t, LPFILETIME pft )
  {
    // January 1, 1970 is unix time start time
    // January 1, 1601 is filetime start time
    // 116444736000000000 is the difference in nanoseconds from January 1, 1601 to January 1, 1970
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
    // January 1, 1970 is unix time start time
    // January 1, 1601 is filetime start time
    // 116444736000000000 is the difference in nanoseconds from January 1, 1601 to January 1, 1970

    uint64_t time = 0;
    FILETIME ft;
    if ( SystemTimeToFileTime( &st, &ft ) )
    {
      // unpack to 64 bit value
      time = ( ( uint64_t )ft.dwHighDateTime << 32 ) | ft.dwLowDateTime;
      // remove difference between filetime and unixtime
      time -= 116444736000000000;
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
