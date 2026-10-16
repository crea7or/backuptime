#pragma once

#include <functional>
#include <memory>

#include "../item_root.h"
#include "coordinator_state.h"

namespace backup {
namespace service {

struct CommitResult {
  bool success = false;
  bool committed = false;
};

// Construct and use on the coordinator thread. The host must supply a protected
// directory; this library never changes ACLs or chooses ProgramData implicitly.
class CoordinatorStore {
 public:

  explicit CoordinatorStore(std::wstring directory, file_ops::Observer observer = {});
  virtual ~CoordinatorStore();
  bool Open(CoordinatorState* state);
  CommitResult Commit(const CoordinatorState& state);

  const std::wstring& lease_path() const {
    return lease_path_;
  }

 protected:

  virtual BOOL Write(HANDLE file, const void* bytes, DWORD size, DWORD* written);
  virtual BOOL Flush(HANDLE file);
  virtual BOOL Close(HANDLE file) noexcept;

 private:

  std::wstring directory_, path_, lease_path_;
  file_ops::Observer observer_;
  ItemRoot guards_;
  HANDLE lock_ = INVALID_HANDLE_VALUE, lease_ = INVALID_HANDLE_VALUE;
  bool ready_ = false;
};

}  // namespace service
}  // namespace backup
