#include "stdafx.h"

#include <gtest/gtest.h>

#include "advanced_filter.h"

namespace {
const uint64_t kSecond = 10000000ull;
const uint64_t kHour = 3600 * kSecond;

FILETIME AsFileTime(uint64_t value) {
  FILETIME time;
  time.dwHighDateTime = DWORD(value >> 32);
  time.dwLowDateTime = DWORD(value & 0xFFFFFFFF);
  return time;
}

uint64_t Now() {
  FILETIME now;
  GetSystemTimeAsFileTime(&now);
  return uint64_t(now.dwHighDateTime) << 32 | now.dwLowDateTime;
}

// whether a full copy is due when the last backup was `ago` before now
bool FullDue(DWORD every, DWORD type, uint64_t ago) {
  AdvancedFilter filter;
  filter.SetOptionCopyFullSourceEveryValue(every);
  filter.SetOptionCopyFullSourceEveryType(type);
  const uint64_t now = Now();
  FILETIME last = AsFileTime(now - ago);
  filter.SetTimeOfLastBackup(&last);
  FILETIME current = AsFileTime(now);
  filter.CalculateFullBackup(&current);
  return filter.DoFullBackup() != FALSE;
}
}  // namespace

TEST(AdvancedFilter, NeverBackedUpIsDueWithoutTouchingCTime) {
  AdvancedFilter filter;  // last backup 0, that is 1601
  filter.SetOptionCopyFullSourceEveryValue(1);
  filter.SetOptionCopyFullSourceEveryType(enTYPE_BACKUPS_DAYS);
  FILETIME now = AsFileTime(Now());
  filter.CalculateFullBackup(&now);
  EXPECT_TRUE(filter.DoFullBackup());
}

TEST(AdvancedFilter, FullCopyOnlyAfterTheIntervalPassed) {
  EXPECT_FALSE(FullDue(2, enTYPE_BACKUPS_HOURS, 1 * kHour));  // was due before the interval passed
  EXPECT_TRUE(FullDue(2, enTYPE_BACKUPS_HOURS, 3 * kHour));
  EXPECT_FALSE(FullDue(10, enTYPE_BACKUPS_MINUTES, 5 * 60 * kSecond));
  EXPECT_TRUE(FullDue(10, enTYPE_BACKUPS_MINUTES, 11 * 60 * kSecond));
}

TEST(AdvancedFilter, DayIsTwentyFourHours) {
  EXPECT_FALSE(FullDue(1, enTYPE_BACKUPS_DAYS, 23 * kHour));
  EXPECT_TRUE(FullDue(1, enTYPE_BACKUPS_DAYS, 25 * kHour));  // a day was counted as 60 hours
}

TEST(AdvancedFilter, ClockMovedBackIsNotDue) {
  EXPECT_FALSE(FullDue(1, enTYPE_BACKUPS_HOURS, 0 - kHour));  // last backup an hour in the future
}

TEST(AdvancedFilter, BackupCountInterval) {
  AdvancedFilter filter;
  filter.SetOptionCopyFullSourceEveryValue(2);
  filter.SetOptionCopyFullSourceEveryType(enTYPE_BACKUPS_COUNT);
  FILETIME now = AsFileTime(Now());
  filter.SetBackupsSinceFullSource(1);
  filter.CalculateFullBackup(&now);
  EXPECT_FALSE(filter.DoFullBackup());
  filter.SetBackupsSinceFullSource(2);
  filter.CalculateFullBackup(&now);
  EXPECT_TRUE(filter.DoFullBackup());
}

TEST(AdvancedFilter, UnitNamesFollowTheEditorChoices) {
  EXPECT_STREQ(L"backups", FullBackupUnitName(enTYPE_BACKUPS_COUNT));
  EXPECT_STREQ(L"minutes", FullBackupUnitName(enTYPE_BACKUPS_MINUTES));
  EXPECT_STREQ(L"hours", FullBackupUnitName(enTYPE_BACKUPS_HOURS));
  EXPECT_STREQ(L"days", FullBackupUnitName(enTYPE_BACKUPS_DAYS));
}
