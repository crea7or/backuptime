#include "stdafx.h"

#include <gtest/gtest.h>

#include "time_utils.h"

namespace {
const CTime kTime(2026, 10, 29, 16, 5, 9);
}

TEST(TimeUtils, FormatTimeExpandsConversions) {
  EXPECT_STREQ(L"backup 2026-10-29 16.05.09", TimeUtils::FormatTime(kTime, L"backup %Y-%m-%d %H.%M.%S").GetString());
  EXPECT_STREQ(L"29", TimeUtils::FormatTime(kTime, L"%#d").GetString());
  EXPECT_STREQ(L"50%", TimeUtils::FormatTime(kTime, L"50%%").GetString());
}

TEST(TimeUtils, FormatTimeKeepsInvalidPercentLiterally) {
  // each of these used to end the process inside the CRT
  EXPECT_STREQ(L"100%", TimeUtils::FormatTime(kTime, L"100%").GetString());
  EXPECT_STREQ(L"%Q 2026", TimeUtils::FormatTime(kTime, L"%Q %Y").GetString());
  EXPECT_STREQ(L"a%#", TimeUtils::FormatTime(kTime, L"a%#").GetString());
}

TEST(TimeUtils, FormatTimeOfEmptyPattern) {
  EXPECT_STREQ(L"", TimeUtils::FormatTime(kTime, L"").GetString());
  EXPECT_STREQ(L"", TimeUtils::FormatTime(kTime, nullptr).GetString());
}
