// Document modified at : Wednesday, May 05, 2010 11:44:17 PM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "action.h"
#include "advanced_filter.h"
#include "file_operations.h"

class ActionCopy : public Action, public AdvancedFilter {
 public:

  ActionCopy();
  virtual ~ActionCopy();

  ActionCopy& operator=(const ActionCopy& actionObject);
  ActionCopy(const ActionCopy& actionObject);

  LPENTRY GetNewCopy();

  BOOL StartAction(const Job*);
  BOOL Edit(DWORD);

  virtual bool Save(picojson::object& entryObject);
  virtual bool Load(picojson::object& entryObject);

  LPFOLDERSCONTAINER GetSourceFolders() {
    return &m_ceSourceFolders;
  }

  LPFOLDERSCONTAINER GetDestinationFolders() {
    return &m_ceDestinationFolders;
  }

  void CountFileCopied() {
    m_dword64CopiedFiles++;
  }

  void CountFileNotCopied() {
    m_dword64NotCopiedFiles++;
  }

  void AddCopiedSize(DWORD64 l_dword64Size) {
    m_dword64CopiedSize += l_dword64Size;
  }

  virtual void OnFileCheckpoint(file_ops::Checkpoint, const std::wstring&) {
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

 protected:

  virtual INT_PTR RunCopyEditor(ActionCopy* draft);

  BOOL m_boolUnusedOption;

  DWORD64 m_dword64CopiedFiles;
  DWORD64 m_dword64NotCopiedFiles;
  DWORD64 m_dword64CopiedSize;

  FoldersContainer m_ceSourceFolders;
  FoldersContainer m_ceDestinationFolders;
  BOOL verify_contents_ = FALSE;
  BOOL allow_decrypted_ = FALSE;
};

typedef ActionCopy* LPACTIONCOPY;
