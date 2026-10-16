// Document modified at : Wednesday, February 07, 2007 12:55:10 PM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "action.h"
#include "engine/transfer.h"
#include "file_operations.h"

class ActionDelete : public Action, public backup::engine::Transfer {
 public:

  ActionDelete();
  ~ActionDelete() override;

  EntryPointer GetNewCopy() override;

  BOOL StartAction(const Job*) override;
  BOOL Edit(DWORD) override;

  FoldersContainerPointer GetSourceFolders() {
    return &source_folders_;
  };

  BOOL GetOptionDeleteFolders() {
    return delete_folders_;
  };

  void SetOptionDeleteFolders(const BOOL delete_folders) {
    delete_folders_ = delete_folders;
  };

  BOOL GetOptionDeleteReadOnly() {
    return delete_read_only_;
  }

  void SetOptionDeleteReadOnly(const BOOL delete_read_only) {
    delete_read_only_ = delete_read_only;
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

  bool Save(picojson::object& entry_object) override;
  bool Load(picojson::object& entry_object) override;

  void OnFileCheckpoint(file_ops::Checkpoint, const std::wstring&) override {
  }

  backup::engine::TransferOptions Options() override {
    backup::engine::TransferOptions options;
    return options;
  }

  backup::engine::TransferStatistics Statistics() const override {
    return {copied_files_, skipped_files_, copied_bytes_};
  }

  void ReportEvent(const backup::engine::Report& report) override {
    ReportNative(report);
  }

 protected:

  virtual INT_PTR RunDeleteEditor(ActionDelete* draft);
  DWORD64 copied_files_;
  DWORD64 skipped_files_;
  DWORD64 copied_bytes_;

  FoldersContainer source_folders_;
  BOOL delete_folders_;
  BOOL delete_read_only_;
};

using ActionDeletePointer = ActionDelete*;
