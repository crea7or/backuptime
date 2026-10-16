#pragma once

#include "../engine/runtime.h"
#include "../item_root.h"

namespace backup {
namespace service {

// Lock ownership belongs to the executing worker, not to a cancellation request
// or a broker-side job record. All participants use the same protected file.
class CrossProcessFileLease : public engine::FileLease {
 public:

  ~CrossProcessFileLease() override;
  static std::unique_ptr<CrossProcessFileLease> Acquire(const std::wstring& path, const engine::Cancellation& cancellation);

 private:

  CrossProcessFileLease() = default;
  ItemRoot guards_;
  HANDLE file_ = INVALID_HANDLE_VALUE;
  bool locked_ = false;
};

}  // namespace service
}  // namespace backup
