#pragma once

#include <functional>

#include "interfaces.h"

namespace backup {
namespace engine {
struct ChainResult {
  bool success;
  bool cancelled;
  size_t attempted;
};

// Exceptions retain their type for the host's boundary handler. No later action
// runs after failure/cancellation, including delete, process and power backends.
ChainResult RunChain(size_t count, const Cancellation& cancellation, const std::function<bool(size_t)>& execute);
}  // namespace engine
}  // namespace backup
