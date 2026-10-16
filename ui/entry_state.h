#pragma once

namespace backup {
namespace ui {

// List rows are observers, never persistent IDs. A copy starts detached; assigning
// a model draft to an observed entry keeps the destination's existing row.
class EntryState {
 public:

  EntryState() = default;

  EntryState(const EntryState&) {
  }

  EntryState& operator=(const EntryState&) {
    return *this;
  }

  int row_ = -1;
};

}  // namespace ui
}  // namespace backup
