// Document modified at : Wednesday, May 05, 2010 11:44:17 PM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "action.h"
#include "advanced_filter.h"
#include "engine/transfer.h"
#include "file_operations.h"

class ActionCopy : public Action, public AdvancedFilter, public backup::engine::Transfer {
 public:

  ActionCopy();
  ~ActionCopy() override;

  ActionCopy& operator=(const ActionCopy& action_object);
  ActionCopy(const ActionCopy& action_object);

  EntryPointer GetNewCopy() override;

  BOOL StartAction(const Job*) override;
  BOOL Edit(DWORD) override;

  bool Save(picojson::object& entry_object) override;
  bool Load(picojson::object& entry_object) override;

  FoldersContainerPointer GetSourceFolders() {
    return &source_folders_;
  }

  FoldersContainerPointer GetDestinationFolders() {
    return &destination_folders_;
  }

  void CountFileCopied() override {
    copied_files_++;
  }

  void CountFileNotCopied() override {
    skipped_files_++;
  }

  void AddCopiedSize(DWORD64 size) override {
    copied_bytes_ += size;
  }

  void OnFileCheckpoint(file_ops::Checkpoint, const std::wstring&) override {
  }

  BOOL GetVerifyContents() const {
    return verify_contents_;
  }

  void SetVerifyContents(BOOL value) {
    verify_contents_ = value;
  }

  BOOL GetAllowDecryptedDestination() const {
    return allow_decrypted_;
  }

  void SetAllowDecryptedDestination(BOOL value) {
    allow_decrypted_ = value;
  }

  backup::engine::TransferOptions Options() override {
    backup::engine::TransferOptions options;
    options.only_changed = GetOptionOnlyNewAndModified();
    options.full_backup = DoFullBackup();
    options.last_backup = GetTimeOfLastBackup();
    options.verify_contents = GetVerifyContents();
    options.allow_decrypted = GetAllowDecryptedDestination();
    return options;
  }

  backup::engine::TransferStatistics Statistics() const override {
    return {copied_files_, skipped_files_, copied_bytes_};
  }

  void ReportEvent(const backup::engine::Report& report) override {
    ReportNative(report);
  }

 protected:

  virtual INT_PTR RunCopyEditor(ActionCopy* draft);

  BOOL unused_option_;

  DWORD64 copied_files_;
  DWORD64 skipped_files_;
  DWORD64 copied_bytes_;

  FoldersContainer source_folders_;
  FoldersContainer destination_folders_;
  BOOL verify_contents_ = FALSE;
  BOOL allow_decrypted_ = FALSE;
};

using ActionCopyPointer = ActionCopy*;
