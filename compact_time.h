#pragma once

// 32 bits time storage with day of week info and without seconds
class CompactTime
{
public:

  #pragma region construction

  CompactTime();
  // construct directly from internal data format (serialization)
  CompactTime( const uint32_t value );
  CompactTime( const SYSTEMTIME& st );

  #pragma endregion

  #pragma region getters and setters

  uint32_t GetMinute() const;
  void SetMinute( const uint32_t minute );
  uint32_t GetHour() const;
  void SetHour( const uint32_t hour );
  uint32_t GetDayOfWeek() const;
  void SetDayOfWeek( const uint32_t dayOfWeek );
  uint32_t GetDay() const;
  void SetDay( const uint32_t day );
  uint32_t GetMonth() const;
  void SetMonth( const uint32_t month );
  uint32_t GetYear() const;
  void SetYear( const uint32_t year );

  #pragma endregion

  #pragma region conversion

  void FromSystemTime( const SYSTEMTIME& st );
  SYSTEMTIME ToSystemTime() const;

  #pragma endregion

  #pragma region operators

  CompactTime& operator=( const CompactTime& ct );
  bool operator==( const CompactTime& two ) const;
  bool operator!=( const CompactTime& two ) const;

  #pragma endregion

  // get minutes since January 1, 1601 (UTC)
  uint64_t GetInMinutes() const;
  void SetFromMinutes( const uint64_t minutes );
  bool IsEmpty() const;

  uint32_t data;
};

