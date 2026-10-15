#include "stdafx.h"

#include "action_sync_dialog.h"

#include "folder_custom.h"
#include "folder_dialog.h"
#include "folder_dynamic.h"

namespace {
class SyncSourceFolderDialog : public FolderDialog {
 public:

  SyncSourceFolderDialog(FilesFolder* folder, CWnd* parent) : FolderDialog(folder, parent) {
  }

 protected:

  BOOL OnInitDialog() override {
    const BOOL result = FolderDialog::OnInitDialog();
    GetDlgItem(IDC_09_CHECK_ONLY_CONTENT)->EnableWindow(FALSE);
    return result;
  }
};

DWORD controls[] = {0x4000, IDC_10_STATIC_00,
                    0x4001, IDC_10_STATIC_01,
                    0x0200, IDOK,
                    0x0201, IDCANCEL,
                    0x0202, IDC_10_STATIC_02,
                    0x0203, IDC_10_STATIC_03,
                    0x4002, IDC_10_BUTTON_SOURCE_ADD,
                    0x4002, IDC_10_BUTTON_DESTINATION_ADD,
                    0x020D, IDC_10_BUTTON_SOURCE_CUSTOM,
                    0x020D, IDC_40_TARGET_CUSTOM,
                    0x0206, IDC_10_BUTTON_SOURCE_EDIT,
                    0x0209, IDC_10_BUTTON_DESTINATION_ADD_DYNAMIC,
                    0x4003, IDC_10_CHECK_ONLY_NEW_MODIFIED,
                    0x4004, IDC_40_DELETE_EXTRA,
                    0x4005, IDC_40_READ_ONLY,
                    0x4006, IDC_40_EXPLANATION,
                    0x4007, IDC_10_BUTTON_HELP,
                    0x4008, IDC_COPY_VERIFY,
                    0x4009, IDC_COPY_ALLOW_DECRYPTED,
                    0};
}  // namespace

ActionSyncDialog::ActionSyncDialog(ActionSync* action, CWnd* parent)
    : ActionDialog(DO_NOT_USE_INFO, action, IDD, parent),
      action_(action),
      only_changed_(action->GetOptionOnlyNewAndModified()),
      delete_extra_(action->GetDeleteExtra()),
      read_only_(action->GetReplaceReadOnly()),
      verify_(action->GetVerifyContents()),
      allow_decrypted_(action->GetAllowDecryptedDestination()) {
  SetWindowSettingsStructure(&Core()->GetWindowsSet()->sync_editor);
}

void ActionSyncDialog::DoDataExchange(CDataExchange* data) {
  ActionDialog::DoDataExchange(data);
  DDX_Control(data, IDC_10_LIST_SOURCE, source_list_);
  DDX_Control(data, IDC_10_LIST_DESTINATION, target_list_);
  DDX_Check(data, IDC_10_CHECK_ONLY_NEW_MODIFIED, only_changed_);
  DDX_Check(data, IDC_40_DELETE_EXTRA, delete_extra_);
  DDX_Check(data, IDC_40_READ_ONLY, read_only_);
  DDX_Check(data, IDC_COPY_VERIFY, verify_);
  DDX_Check(data, IDC_COPY_ALLOW_DECRYPTED, allow_decrypted_);
}

BEGIN_MESSAGE_MAP(ActionSyncDialog, ActionDialog)
ON_BN_CLICKED(IDC_10_BUTTON_SOURCE_ADD, OnSourceBrowse)
ON_BN_CLICKED(IDC_10_BUTTON_DESTINATION_ADD, OnTargetBrowse)
ON_BN_CLICKED(IDC_10_BUTTON_SOURCE_CUSTOM, OnSourceCustom)
ON_BN_CLICKED(IDC_40_TARGET_CUSTOM, OnTargetCustom)
ON_BN_CLICKED(IDC_10_BUTTON_DESTINATION_ADD_DYNAMIC, OnTargetDynamic)
ON_BN_CLICKED(IDC_10_BUTTON_SOURCE_EDIT, OnSourceSettings)
ON_BN_CLICKED(IDC_10_BUTTON_HELP, OnButtonHelp)
END_MESSAGE_MAP()

BOOL ActionSyncDialog::OnInitDialog() {
  ActionDialog::OnInitDialog();
  Core()->GetLanguage()->OnInitWindow(this, controls);
  action_->GetSourceFolders()->AddListCtrlColumns(&source_list_);
  action_->GetSourceFolders()->AddItemsToListCtrl(&source_list_);
  action_->GetDestinationFolders()->AddListCtrlColumns(&target_list_);
  action_->GetDestinationFolders()->AddItemsToListCtrl(&target_list_);
  EnableControl(action_->GetSourceFolders()->GetEntriesCount() == 1, IDC_10_BUTTON_SOURCE_EDIT);
  return TRUE;
}

void ActionSyncDialog::ReplaceFolder(BOOL source, std::unique_ptr<FilesFolder> folder) {
  FoldersContainer* folders = source ? action_->GetSourceFolders() : action_->GetDestinationFolders();
  CEListCtrl* list = source ? &source_list_ : &target_list_;
  list->DeleteAllItems();
  folders->DeleteAll();
  folder->SetContent(TRUE);
  folders->AddAndList(folder.release(), list);
  if (source) {
    EnableControl(TRUE, IDC_10_BUTTON_SOURCE_EDIT);
  }
}

void ActionSyncDialog::Browse(BOOL source) {
  CString path;
  if (!CEFile::PickTheFolder(this, &path)) {
    return;
  }
  std::unique_ptr<FilesFolder> folder(new FilesFolder);
  FoldersContainer* folders = source ? action_->GetSourceFolders() : action_->GetDestinationFolders();
  if (folders->GetEntriesCount() == 1) {
    *folder = *static_cast<FilesFolder*>(folders->GetEntry(0));
  }
  // A plain folder intentionally replaces any custom/dynamic path expression.
  picojson::object saved;
  folder->Save(saved);
  saved["type"] = picojson::value(int64_t(TYPE_FOLDER));
  folder->Load(saved);
  folder->SetAlias(path);
  ReplaceFolder(source, std::move(folder));
}

void ActionSyncDialog::Configure(BOOL source, TYPE_ENTRY type) {
  FoldersContainer* folders = source ? action_->GetSourceFolders() : action_->GetDestinationFolders();
  std::unique_ptr<FilesFolder> folder;
  if (folders->GetEntriesCount() == 1 && folders->GetEntry(0)->GetType() == type) {
    folder.reset(static_cast<FilesFolder*>(folders->GetEntry(0)->GetNewCopy()));
  } else {
    folder.reset(static_cast<FilesFolder*>(folders->GetNew(type)));
  }
  if (folder && folder->Edit(1)) {
    ReplaceFolder(source, std::move(folder));
  }
}

void ActionSyncDialog::OnSourceBrowse() {
  Browse(TRUE);
}

void ActionSyncDialog::OnTargetBrowse() {
  Browse(FALSE);
}

void ActionSyncDialog::OnSourceCustom() {
  Configure(TRUE, TYPE_FOLDER_CUSTOM);
}

void ActionSyncDialog::OnTargetCustom() {
  Configure(FALSE, TYPE_FOLDER_CUSTOM);
}

void ActionSyncDialog::OnTargetDynamic() {
  Configure(FALSE, TYPE_FOLDER_DYNAMIC);
}

void ActionSyncDialog::OnSourceSettings() {
  if (action_->GetSourceFolders()->GetEntriesCount() != 1) {
    return;
  }
  std::unique_ptr<FilesFolder> folder(static_cast<FilesFolder*>(action_->GetSourceFolders()->GetEntry(0)->GetNewCopy()));
  folder->SetContent(TRUE);
  SyncSourceFolderDialog dialog(folder.get(), this);
  if (dialog.DoModal() == IDOK) {
    ReplaceFolder(TRUE, std::move(folder));
  }
}

void ActionSyncDialog::OnOK() {
  if (!UpdateData()) {
    return;
  }
  if (!action_->HasSingleFolderPair() || m_csAlias.IsEmpty()) {
    CString message;
    Core()->GetLanguage()->GetString(0x40, 0x12, &message);
    MessageBox(message, nullptr, MB_OK | MB_ICONEXCLAMATION);
    return;
  }
  action_->SetAlias(m_csAlias);
  action_->SetDescription(m_csDescription);
  action_->SetOptionOnlyNewAndModified(only_changed_);
  action_->SetDeleteExtra(delete_extra_);
  action_->SetReplaceReadOnly(read_only_);
  action_->SetVerifyContents(verify_);
  action_->SetAllowDecryptedDestination(allow_decrypted_);
  ActionDialog::OnOK();
}

void ActionSyncDialog::OnButtonHelp() {
  ShellExecute(GetSafeHwnd(), L"open", L"HH.EXE", L"ms-its:backuptime.chm::/html/action-sync.html", nullptr, SW_SHOWDEFAULT);
}
