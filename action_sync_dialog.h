#pragma once

#include "action_dialog.h"
#include "action_sync.h"

class ActionSyncDialog : public ActionDialog {
 public:

  enum { IDD = IDD_40_ACTION_SYNC };

  explicit ActionSyncDialog(ActionSync* action, CWnd* parent = nullptr);

 protected:

  void DoDataExchange(CDataExchange* data) override;
  BOOL OnInitDialog() override;
  void OnOK() override;
  afx_msg void OnSourceBrowse();
  afx_msg void OnTargetBrowse();
  afx_msg void OnSourceCustom();
  afx_msg void OnTargetCustom();
  afx_msg void OnTargetDynamic();
  afx_msg void OnSourceSettings();
  afx_msg void OnButtonHelp() override;
  DECLARE_MESSAGE_MAP()

 private:

  void Browse(BOOL source);
  void Configure(BOOL source, TYPE_ENTRY type);
  void ReplaceFolder(BOOL source, std::unique_ptr<FilesFolder> folder);
  ActionSync* action_;
  CEListCtrl source_list_;
  CEListCtrl target_list_;
  BOOL only_changed_;
  BOOL delete_extra_;
  BOOL read_only_;
  BOOL verify_;
  BOOL allow_decrypted_;
};
