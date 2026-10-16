// Document modified at : Sunday, May 02, 2010 7:36:26 PM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "action.h"
#include "advanced_filter.h"
#include "engine/transfer.h"

class CE7Zip;

class Action7zip : public Action, public AdvancedFilter, public backup::engine::Transfer {
 public:

  Action7zip();
  ~Action7zip() override;

  Action7zip& operator=(const Action7zip& action_object);
  Action7zip(const Action7zip& action_object);

  EntryPointer GetNewCopy() override;

  BOOL StartAction(const Job*) override;
  BOOL Edit(DWORD) override;

  FoldersContainerPointer Action7zip::GetSourceFolders() {
    return &source_folders_;
  }

  FoldersContainerPointer Action7zip::GetDestinationFolders() {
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

  bool Save(picojson::object& entry_object) override;
  bool Load(picojson::object& entry_object) override;

  backup::engine::TransferOptions Options() override {
    backup::engine::TransferOptions options;
    options.only_changed = GetOptionOnlyNewAndModified();
    options.full_backup = DoFullBackup();
    options.last_backup = GetTimeOfLastBackup();
    return options;
  }

  backup::engine::TransferStatistics Statistics() const override {
    return {copied_files_, skipped_files_, copied_bytes_};
  }

  void ReportEvent(const backup::engine::Report& report) override {
    ReportNative(report);
  }

 protected:

  virtual INT_PTR RunArchiveEditor(Action7zip* draft);
  // Override the final writer for controlled adapter tests without loading a DLL.
  virtual BOOL WriteArchive(CE7Zip* archive, LPCWSTR path);

  FoldersContainer source_folders_;
  FoldersContainer destination_folders_;


  DWORD64 copied_files_;
  DWORD64 skipped_files_;
  DWORD64 copied_bytes_;
};

using Action7zipPointer = Action7zip*;
