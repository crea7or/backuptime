// Document modified at : Thursday, May 13, 2010 9:18:41 PM , by user : Pavel Sokolov , from computer : CREA7OR
// Event.h: interface for the Event class.
#pragma once

#include "entry.h"

struct EVENT_DATA
{
  TYPE_ENTRY type;
  union
  {
    COMPACT_TIME time;
    struct
    {
      UINT message;
      WPARAM wParam;
      LPARAM lParam;
    } MSG;
  } DATA;
};

// no seconds in 32 bits storage with day of week info
struct COMPACT_TIME
{
  #pragma region getters and setters
  uint32_t GetMinute() const
  {
    return data & 0x3F; // 63 - 6 bits
  }

  void SetMinute( const uint32_t minute )
  {
    data = ( data & 0xFFFFFFC0 ) | ( minute & 0x3F );
  }

  uint32_t GetHour() const
  {
    return ( data >> 6 ) & 0x0F; // 15 - 4 bits
  }

  void SetHour( const uint32_t hour )
  {
    data = ( data & 0xFFFFFC3F ) | (( hour & 0x0F ) << 6 );
  }

  uint32_t GetDayOfWeek() const
  {
    return ( data >> 10 ) & 0x07; // 7 - 3 bits
  }

  void SetDayOfWeek( const uint32_t dayOfWeek )
  {
    data = ( data & 0xFFFFE3FF ) | ( ( dayOfWeek & 0x07 ) << 10 );
  }

  uint32_t GetDay() const
  {
    return ( data >> 13 ) & 0x1F; // 31 - 5 bits
  }

  void SetDay( const uint32_t day )
  {
    data = ( data & 0xFFFC1FFF ) | ( ( day & 0x1F ) << 13 );
  }

  uint32_t GetMonth() const
  {
    return ( data >> 18 ) & 0x0F; // 15 - 4 bits
  }

  void SetMonth( const uint32_t month )
  {
    data = ( data & 0xFFC3FFFF ) | ( ( month & 0x0F ) << 18 );
  }

  uint32_t GetYear() const
  {
    return 1970 + ( data >> 22 ) & 0x3FF; // 1023 - 10 bits
  }

  void SetYear( const uint32_t year )
  {
    if ( year >= 1970 && year <= 2993 )
    {
      year -= 1970;
      data = ( data & 0x003FFFFF ) | ( ( year & 0x3FF ) << 22 );
    }
  }
  #pragma endregion

  #pragma region conversion

  void FromSystemTime( const SYSTEMTIME& st )
  {
    SetYear( st.wYear );
    SetMonth( st.wMonth );
    SetDayOfWeek( st.wDayOfWeek );
    SetDay( st.wDay );
    SetHour( st.wHour );
    SetMinute( st.wMinute );
  }

  SYSTEMTIME ToSystemTime()
  {
    SYSTEMTIME st = { 0 };
    st.wYear = ( WORD )GetYear();
    st.wMonth = ( WORD )GetMonth();
    st.wDayOfWeek = ( WORD )GetDayOfWeek();
    st.wDay = ( WORD )GetDay();
    st.wHour = ( WORD )GetHour();
    st.wMinute = (WORD)GetMinute();
    return st;
  }

  #pragma endregion

  COMPACT_TIME()
  {
    SYSTEMTIME st;
    GetSystemTime( &st );
    FromSystemTime( st );
  }

  COMPACT_TIME( const SYSTEMTIME& st)
  {
    FromSystemTime( st );
  }

  COMPACT_TIME& operator=( const COMPACT_TIME& ct )
  {
    data = ct.data;
    return *this;
  }

  uint32_t data;
};


class Event : public  Entry
{
public:
  Event( TYPE_ENTRY l_enType = TYPE_NULL );
  virtual ~Event();

  LPENTRY GetNewCopy() = 0;
  BOOL GetListDispInfo( LVITEM* lp_mfcListItem );
  virtual int GetImage() = 0;

  virtual BOOL Check( const CTime* lp_mfcCheckTime )
  {
    return FALSE;
  }

  virtual BOOL Check( const EVENT_DATA* dataPtr )
  {
    return FALSE;
  }

};

typedef Event* LPEVENT;
