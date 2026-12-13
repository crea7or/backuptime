#include "stdafx.h"
#include "time_utils.h"

namespace TimeUtils
{
  CString FormatTime( const CTime& time, LPCWSTR pattern )
  {
    // conversions accepted by the CRT strftime, optionally after the '#' flag
    static const wchar_t conversions[] = L"aAbBcCdDeFgGhHIjmMnprRStTuUVwWxXyYzZ%";
    CString safe;
    for ( LPCWSTR current = pattern != NULL ? pattern : L""; *current != 0; ++current )
    {
      if ( *current != L'%' )
      {
        safe += *current;
        continue;
      }
      LPCWSTR conversion = current + 1;
      if ( *conversion == L'#' )
      {
        ++conversion;
      }
      if ( *conversion != 0 && wcschr( conversions, *conversion ) != NULL )
      {
        safe.Append( current, int( conversion - current + 1 ));
        current = conversion;
      }
      else
      {
        safe += L"%%";
      }
    }
    return safe.IsEmpty() ? safe : time.Format( safe );
  }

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
