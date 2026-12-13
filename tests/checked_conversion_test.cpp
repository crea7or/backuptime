#include "stdafx.h"
#include "checked_conversion.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <limits>
#include <stdexcept>


TEST(CheckedConversion, IntCountsRejectOverflowAndNegativeValues) {
  const uint64_t maximum = (std::numeric_limits<int>::max)();
  EXPECT_EQ(0, checked_conversion::Count<int>(size_t(0)));
  EXPECT_EQ(123, checked_conversion::Count<int>(INT_PTR(123)));
  EXPECT_EQ(maximum, checked_conversion::Count<int>(maximum));
  EXPECT_THROW(checked_conversion::Count<int>(maximum + 1), std::length_error);
  EXPECT_THROW(checked_conversion::Count<int>(INT_PTR(-1)), std::length_error);
  EXPECT_THROW(checked_conversion::Count<int>((std::numeric_limits<size_t>::max)()), std::length_error);
}

TEST(CheckedConversion, DwordCountsRetainTheUnsignedRangeWithoutWrapping) {
  const uint64_t maximum = (std::numeric_limits<DWORD>::max)();
  EXPECT_EQ(maximum, checked_conversion::Count<DWORD>(maximum));
  EXPECT_EQ(0u, checked_conversion::Count<DWORD>(0));
  EXPECT_EQ(4096u, checked_conversion::Count<DWORD>(ptrdiff_t(4096)));
  EXPECT_THROW(checked_conversion::Count<DWORD>(maximum + 1), std::length_error);
  EXPECT_THROW(checked_conversion::Count<DWORD>(ptrdiff_t(-1)), std::length_error);
}

TEST(CheckedConversion, PointerSizedCountsKeepValuesAbove32Bits) {
  const uint64_t above32 = uint64_t(1) << 40;
  EXPECT_EQ(above32, checked_conversion::Count<UINT_PTR>(above32));
  EXPECT_EQ(above32, checked_conversion::Count<INT_PTR>(above32));
}
