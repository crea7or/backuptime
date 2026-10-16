#include "stdafx.h"

#include "compact_time.h"

#pragma region constructors

CompactTime::CompactTime() {
  SYSTEMTIME st;
  GetSystemTime(&st);
  FromSystemTime(st);
}

// construct directly from internal data
CompactTime::CompactTime(const uint64_t value) {
  data_ = value;
}

CompactTime::CompactTime(const SYSTEMTIME& st) {
  FromSystemTime(st);
}

#pragma endregion

#pragma region operators

CompactTime& CompactTime::operator=(const CompactTime& ct) {
  data_ = ct.data_;
  return *this;
}

bool CompactTime::operator==(const CompactTime& two) const {
  return data_ == two.data_;
}

bool CompactTime::operator!=(const CompactTime& two) const {
  return data_ != two.data_;
}

#pragma endregion

#pragma region getters and setters

uint32_t CompactTime::GetMinute() const {
  return data_ & 0x3F;  // 63 - 6 bits
}

void CompactTime::SetMinute(const uint32_t minute) {
  data_ = (data_ & ~uint64_t(0x3F)) | (minute & 0x3F);
}

uint32_t CompactTime::GetHour() const {
  return (data_ >> 6) & 0x1F;  // 31 - 5 bits
}

void CompactTime::SetHour(const uint32_t hour) {
  data_ = (data_ & ~(uint64_t(0x1F) << 6)) | (uint64_t(hour & 0x1F) << 6);
}

uint32_t CompactTime::GetDayOfWeek() const {
  return (data_ >> 11) & 0x07;  // 7 - 3 bits
}

void CompactTime::SetDayOfWeek(const uint32_t day_of_week) {
  data_ = (data_ & ~(uint64_t(0x07) << 11)) | (uint64_t(day_of_week & 0x07) << 11);
}

uint32_t CompactTime::GetDay() const {
  return (data_ >> 14) & 0x1F;  // 31 - 5 bits
}

void CompactTime::SetDay(const uint32_t day) {
  data_ = (data_ & ~(uint64_t(0x1F) << 14)) | (uint64_t(day & 0x1F) << 14);
}

uint32_t CompactTime::GetMonth() const {
  return (data_ >> 19) & 0x0F;  // 15 - 4 bits
}

void CompactTime::SetMonth(const uint32_t month) {
  data_ = (data_ & ~(uint64_t(0x0F) << 19)) | (uint64_t(month & 0x0F) << 19);
}

uint32_t CompactTime::GetYear() const {
  return 1970 + static_cast<uint32_t>((data_ >> 23) & 0x3FF);
}

void CompactTime::SetYear(const uint32_t year) {
  if (year >= 1970 && year <= 2993) {
    data_ = (data_ & ~(uint64_t(0x3FF) << 23)) | (uint64_t((year - 1970) & 0x3FF) << 23);
  }
}

#pragma endregion

#pragma region conversion

void CompactTime::FromSystemTime(const SYSTEMTIME& st) {
  data_ = 0;
  FILETIME validated;
  if (st.wYear < 1970 || st.wYear > 2993 || !SystemTimeToFileTime(&st, &validated)) {
    return;
  }
  SetYear(st.wYear);
  SetMonth(st.wMonth);
  SetDayOfWeek(st.wDayOfWeek);
  SetDay(st.wDay);
  SetHour(st.wHour);
  SetMinute(st.wMinute);
}

SYSTEMTIME CompactTime::ToSystemTime() const {
  SYSTEMTIME st = {0};
  st.wYear = (WORD)GetYear();
  st.wMonth = (WORD)GetMonth();
  st.wDayOfWeek = (WORD)GetDayOfWeek();
  st.wDay = (WORD)GetDay();
  st.wHour = (WORD)GetHour();
  st.wMinute = (WORD)GetMinute();
  // no seconds in compact time
  st.wSecond = 0;
  return st;
}

#pragma endregion

// Get minutes since January 1, 1970 (UTC).
uint64_t CompactTime::GetInMinutes() const {
  if (!IsValid()) {
    return 0;
  }
  SYSTEMTIME st(ToSystemTime());
  uint64_t time = TimeUtils::SystemTimeToUnixTime(st);
  return (time / 60);
}

bool CompactTime::SetFromMinutes(const uint64_t minutes) {
  data_ = 0;
  if (minutes > ((std::numeric_limits<uint64_t>::max)() - 116444736000000000ULL) / 600000000ULL) {
    return false;
  }
  // January 1, 1970 is unix time start time
  // January 1, 1601 is filetime start time
  // 116444736000000000 is the difference in nanoseconds from January 1, 1601 to January 1, 1970
  // seconds * nanaseconds + difference
  uint64_t time = ((uint64_t)minutes * 60 * 10000000) + 116444736000000000;
  FILETIME ft;
  ft.dwLowDateTime = (DWORD)time;
  ft.dwHighDateTime = (DWORD)(time >> 32);
  SYSTEMTIME st = {};
  if (FileTimeToSystemTime(&ft, &st) && st.wYear >= 1970 && st.wYear <= 2993) {
    FromSystemTime(st);
    return IsValid();
  }
  return false;
}

bool CompactTime::IsEmpty() const {
  return data_ == 0;
}

bool CompactTime::IsValid() const {
  const SYSTEMTIME st = ToSystemTime();
  FILETIME time;
  return !IsEmpty() && st.wDayOfWeek <= 6 && SystemTimeToFileTime(&st, &time) != FALSE;
}
