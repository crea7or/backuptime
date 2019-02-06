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

bool CompactTime::operator==( const CompactTime& two )
{
  return data == two.data;
}

bool CompactTime::operator!=( const CompactTime& two )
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
  return 1970 + ( data >> 22 ) & 0x3FF; // 1023 - 10 bits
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
  SetYear( st.wYear );
  SetMonth( st.wMonth );
  SetDayOfWeek( st.wDayOfWeek );
  SetDay( st.wDay );
  SetHour( st.wHour );
  SetMinute( st.wMinute );
}

SYSTEMTIME CompactTime::ToSystemTime()
{
  SYSTEMTIME st = { 0 };
  st.wYear = ( WORD )GetYear();
  st.wMonth = ( WORD )GetMonth();
  st.wDayOfWeek = ( WORD )GetDayOfWeek();
  st.wDay = ( WORD )GetDay();
  st.wHour = ( WORD )GetHour();
  st.wMinute = ( WORD )GetMinute();
  return st;
}

#pragma endregion

// get minutes since January 1, 1601 (UTC)
uint32_t CompactTime::GetInMinutes()
{
  SYSTEMTIME st( ToSystemTime() );
  uint64_t time = TimeUtils::SystemTimeToUnixTime( st );
  return ( uint32_t )( time / 60 );
}
