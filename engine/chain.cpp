#include "stdafx.h"

#include "chain.h"

namespace backup {
namespace engine {
ChainResult RunChain(size_t count, const Cancellation& cancellation, const std::function<bool(size_t)>& execute) {
  if (cancellation.IsCancelled())
    return {false, true, 0};
  for (size_t i = 0; i < count; ++i) {
    if (cancellation.IsCancelled())
      return {false, true, i};
    if (!execute(i))
      return {false, cancellation.IsCancelled(), i + 1};
  }
  return {true, false, count};
}
}  // namespace engine
}  // namespace backup
