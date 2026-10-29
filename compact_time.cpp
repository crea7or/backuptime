#include "stdafx.h"
#include "compact_time.h"

#pragma region constructors

CompactTime::CompactTime()
{
  SYSTEMTIME st;
  GetSystemTime( &st );
  FromSystemTime( st );
}

// construct directly from internal data
CompactTime::CompactTime( const uint32_t value )
{
  data = value;
}

CompactTime::CompactTime( const SYSTEMTIME& st )
{
  FromSystemTime( st );
}

#pragma endregion

#pragma region operators

CompactTime& CompactTime::operator=( const CompactTime& ct )
{
  data = ct.data;
  return *this;
}

bool CompactTime::operator==( const CompactTime& two ) const
{
  return data == two.data;
}

bool CompactTime::operator!=( const CompactTime& two ) const
{
  return data != two.data;
}

#pragma endregion

#pragma region getters and setters

uint32_t CompactTime::GetMinute() const
{
  return data & 0x3F; // 63 - 6 bits
}

void CompactTime::SetMinute( const uint32_t minute )
{
  data = ( data & 0xFFFFFFC0 ) | ( minute & 0x3F );
}

uint32_t CompactTime::GetHour() const
{
  return ( data >> 6 ) & 0x0F; // 15 - 4 bits
}

void CompactTime::SetHour( const uint32_t hour )
{
  data = ( data & 0xFFFFFC3F ) | ( ( hour & 0x0F ) << 6 );
}

uint32_t CompactTime::GetDayOfWeek() const
{
  return ( data >> 10 ) & 0x07; // 7 - 3 bits
}

void CompactTime::SetDayOfWeek( const uint32_t dayOfWeek )
{
  data = ( data & 0xFFFFE3FF ) | ( ( dayOfWeek & 0x07 ) << 10 );
}

uint32_t CompactTime::GetDay() const
{
  return ( data >> 13 ) & 0x1F; // 31 - 5 bits
}

void CompactTime::SetDay( const uint32_t day )
{
  data = ( data & 0xFFFC1FFF ) | ( ( day & 0x1F ) << 13 );
}

uint32_t CompactTime::GetMonth() const
{
  return ( data >> 18 ) & 0x0F; // 15 - 4 bits
}

void CompactTime::SetMonth( const uint32_t month )
{
  data = ( data & 0xFFC3FFFF ) | ( ( month & 0x0F ) << 18 );
}

uint32_t CompactTime::GetYear() const
{
  return 1970 + ( data >> 22 ); // 1023 - 10 bits
}

void CompactTime::SetYear( const uint32_t year )
{
  if ( year >= 1970 && year <= 2993 )
  {
    data = ( data & 0x003FFFFF ) | ( ( ( year - 1970 ) & 0x3FF ) << 22 );
  }
}

#pragma endregion

#pragma region conversion

void CompactTime::FromSystemTime( const SYSTEMTIME& st )
{
  data = 0;
  SetYear( st.wYear );
  SetMonth( st.wMonth );
  SetDayOfWeek( st.wDayOfWeek );
  SetDay( st.wDay );
  SetHour( st.wHour );
  SetMinute( st.wMinute );
}

SYSTEMTIME CompactTime::ToSystemTime() const
{
  SYSTEMTIME st = { 0 };
  st.wYear = ( WORD )GetYear();
  st.wMonth = ( WORD )GetMonth();
  st.wDayOfWeek = ( WORD )GetDayOfWeek();
  st.wDay = ( WORD )GetDay();
  st.wHour = ( WORD )GetHour();
  st.wMinute = ( WORD )GetMinute();
  // no seconds in compact time
  st.wSecond = 0;
  return st;
}

#pragma endregion

// get minutes since January 1, 1601 (UTC)
uint64_t CompactTime::GetInMinutes() const
{
  // an unset time is stored as 0 and restored as unset, see SetFromMinutes
  if ( IsEmpty())
  {
    return 0;
  }
  SYSTEMTIME st( ToSystemTime() );
  uint64_t time = TimeUtils::SystemTimeToUnixTime( st );
  return ( time / 60 );
}

// set from minutes since January 1, 1601 (UTC)
void CompactTime::SetFromMinutes( const uint64_t minutes )
{
  // 0 means never set ("never activated"), not 1 January 1970
  if ( minutes == 0 )
  {
    data = 0;
    return;
  }
  // January 1, 1970 is unix time start time
  // January 1, 1601 is filetime start time
  // 116444736000000000 is the difference in nanoseconds from January 1, 1601 to January 1, 1970
  // seconds * nanaseconds + difference
  uint64_t time = (( uint64_t) minutes * 60 * 10000000) + 116444736000000000;
  FILETIME ft;
  ft.dwLowDateTime = ( DWORD )time;
  ft.dwHighDateTime = ( DWORD )( time >> 32 );
  SYSTEMTIME st;
  if ( FileTimeToSystemTime( &ft, &st ) )
  {
    FromSystemTime( st );
  }
}

bool CompactTime::IsEmpty() const
{
  return data == 0;
}
