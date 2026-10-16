// Document modified at : Sunday, May 02, 2010 7:36:26 PM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "action.h"
#include "advanced_filter.h"
#include "engine/transfer.h"

class CE7Zip;

class Action7zip : public Action, public AdvancedFilter, public backup::engine::Transfer {
 public:

  Action7zip();
  virtual ~Action7zip();

  Action7zip& operator=(const Action7zip& actionObject);
  Action7zip(const Action7zip& actionObject);

  LPENTRY GetNewCopy();

  BOOL StartAction(const Job*);
  BOOL Edit(DWORD);

  LPFOLDERSCONTAINER Action7zip::GetSourceFolders() {
    return &m_ceSourceFolders;
  }

  LPFOLDERSCONTAINER Action7zip::GetDestinationFolders() {
    return &m_ceDestinationFolders;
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

  backup::engine::TransferOptions Options() override {
    backup::engine::TransferOptions options;
    options.only_changed = GetOptionOnlyNewAndModified();
    options.full_backup = DoFullBackup();
    options.last_backup = GetTimeOfLastBackup();
    return options;
  }

  backup::engine::TransferStatistics Statistics() const override {
    return {m_dword64CopiedFiles, m_dword64NotCopiedFiles, m_dword64CopiedSize};
  }

  void ReportEvent(const backup::engine::Report& report) override {
    ReportNative(report);
  }

 protected:

  virtual INT_PTR RunArchiveEditor(Action7zip* draft);
  // Override the final writer for controlled adapter tests without loading a DLL.
  virtual BOOL WriteArchive(CE7Zip* archive, LPCWSTR path);

  FoldersContainer m_ceSourceFolders;
  FoldersContainer m_ceDestinationFolders;


  DWORD64 m_dword64CopiedFiles;
  DWORD64 m_dword64NotCopiedFiles;
  DWORD64 m_dword64CopiedSize;
};

typedef Action7zip* LPACTION7ZIP;
