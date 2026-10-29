#pragma once

#include <cstdint>
#include <limits>
#include <stdexcept>
#include <type_traits>

namespace checked_conversion {
namespace detail {
template <typename T>
bool Negative(T value, std::true_type) {
  return value < 0;
}

template <typename T>
bool Negative(T, std::false_type) {
  return false;
}
}  // namespace detail

// Counts and byte lengths must never wrap when passed to narrower Win32/MFC APIs.
template <typename To, typename From>
To Count(From value) {
  static_assert(std::is_integral<To>::value && std::is_integral<From>::value, "Counts must be integral");
  if (detail::Negative(value, typename std::is_signed<From>::type()) ||
      static_cast<uintmax_t>(value) > static_cast<uintmax_t>((std::numeric_limits<To>::max)()))
    throw std::length_error("Count exceeds the destination range");
  return static_cast<To>(value);
}
}  // namespace checked_conversion
