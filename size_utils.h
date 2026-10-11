#pragma once

#include <cstddef>
#include <limits>
#include <stdexcept>

namespace size_utils {
template <typename T>
T CheckedSize(std::size_t value) {
  if (value > static_cast<std::size_t>((std::numeric_limits<T>::max)())) {
    throw std::overflow_error("Size exceeds the destination API's range");
  }
  return static_cast<T>(value);
}
}  // namespace size_utils
