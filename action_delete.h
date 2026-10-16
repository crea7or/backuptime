// Document modified at : Wednesday, February 07, 2007 12:55:10 PM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "action.h"
#include "engine/transfer.h"
#include "file_operations.h"

class ActionDelete : public Action, public backup::engine::Transfer {
 public:

  ActionDelete();
  virtual ~ActionDelete();

  LPENTRY GetNewCopy();

  BOOL StartAction(const Job*);
  BOOL Edit(DWORD);

  LPFOLDERSCONTAINER GetSourceFolders() {
    return &m_ceSourceFolders;
  };

  BOOL GetOptionDeleteFolders() {
    return m_boolDeleteFolders;
  };

  void SetOptionDeleteFolders(const BOOL l_boolDeleteFolders) {
    m_boolDeleteFolders = l_boolDeleteFolders;
  };

  BOOL GetOptionDeleteReadOnly() {
    return m_boolDeleteReadOnly;
  }

  void SetOptionDeleteReadOnly(const BOOL l_boolDelereReadOnly) {
    m_boolDeleteReadOnly = l_boolDelereReadOnly;
  }

  void CountFileCopied() override {
    m_dword64CopiedFiles++;
  }

  void CountFileNotCopied() override {
    m_dword64NotCopiedFiles++;
  }

  void AddCopiedSize(DWORD64 l_dword64Size) override {
    m_dword64CopiedSize += l_dword64Size;
  }

  virtual bool Save(picojson::object& entryObject);
  virtual bool Load(picojson::object& entryObject);

  virtual void OnFileCheckpoint(file_ops::Checkpoint, const std::wstring&) {
  }

  backup::engine::TransferOptions Options() override {
    backup::engine::TransferOptions options;
    return options;
  }

  backup::engine::TransferStatistics Statistics() const override {
    return {m_dword64CopiedFiles, m_dword64NotCopiedFiles, m_dword64CopiedSize};
  }

  void ReportEvent(const backup::engine::Report& report) override {
    ReportNative(report);
  }

 protected:

  virtual INT_PTR RunDeleteEditor(ActionDelete* draft);
  DWORD64 m_dword64CopiedFiles;
  DWORD64 m_dword64NotCopiedFiles;
  DWORD64 m_dword64CopiedSize;

  FoldersContainer m_ceSourceFolders;
  BOOL m_boolDeleteFolders;
  BOOL m_boolDeleteReadOnly;
};

typedef ActionDelete* LPACTIONDELETE;
