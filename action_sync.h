#pragma once

#include <string>

#include "action_copy.h"
#include "file_operations.h"

// A scheduled, one-way directory mirror. Inheriting copy's folder/progress model
// also preserves the established worker event binding and deep-copy behavior.
class ActionSync : public ActionCopy {
 public:

  ActionSync();
  ActionSync(const ActionSync& other);
  ActionSync& operator=(const ActionSync& other) = default;
  EntryPointer GetNewCopy() override;
  BOOL StartAction(const Job*) override;
  BOOL Edit(DWORD = 0) override;
  bool Save(picojson::object& object) override;
  bool Load(picojson::object& object) override;

  BOOL GetDeleteExtra() const {
    return delete_extra_;
  }

  void SetDeleteExtra(BOOL value) {
    delete_extra_ = value;
  }

  BOOL GetReplaceReadOnly() const {
    return replace_read_only_;
  }

  void SetReplaceReadOnly(BOOL value) {
    replace_read_only_ = value;
  }

  bool HasSingleFolderPair() const;

  using ScanStatistics = backup::engine::ScanStatistics;

  const ScanStatistics& GetScanStatistics() const {
    return statistics_;
  }

  using Checkpoint = file_ops::Checkpoint;

  backup::engine::TransferOptions Options() override {
    auto options = ActionCopy::Options();
    options.delete_extra = GetDeleteExtra();
    options.replace_read_only = GetReplaceReadOnly();
    return options;
  }

 protected:

  virtual INT_PTR RunEditor(ActionSync* draft);

  // Allows deterministic filesystem-change regressions at operation boundaries.
  virtual void OnCheckpoint(Checkpoint, const std::wstring&) {
  }

 private:

  BOOL delete_extra_ = TRUE;
  BOOL replace_read_only_ = FALSE;
  ScanStatistics statistics_;
};
