// Document modified at : Thursday, April 20, 2017 3:50:09 AM , by user : Pavel , from computer : CREA7OR
#include "stdafx.h"

#include "action_copy_dialog.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif


DWORD g_controls010[] = {LNG_COPY_LIST_OF_SOURCE_FOLDERS_FOR_COPYING,
                         IDC_10_STATIC_00,
                         LNG_COMMON_OK,
                         IDOK,
                         LNG_COMMON_CANCEL,
                         IDCANCEL,
                         LNG_COMMON_ALIAS,
                         IDC_10_STATIC_02,
                         LNG_COMMON_DESCRIPTION,
                         IDC_10_STATIC_03,
                         LNG_COMMON_ADD,
                         IDC_10_BUTTON_SOURCE_ADD,
                         LNG_COMMON_DELETE,
                         IDC_10_BUTTON_SOURCE_DELETE,
                         LNG_COMMON_SET_UP,
                         IDC_10_BUTTON_SOURCE_EDIT,
                         LNG_COMMON_ADD,
                         IDC_10_BUTTON_DESTINATION_ADD,
                         LNG_COMMON_DELETE,
                         IDC_10_BUTTON_DESTINATION_DELETE,
                         LNG_COMMON_ADD_DYNAMIC,
                         IDC_10_BUTTON_DESTINATION_ADD_DYNAMIC,
                         LNG_COMMON_SET_UP,
                         IDC_10_BUTTON_DESTINATION_EDIT,
                         LNG_COMMON_ADD_CUSTOM,
                         IDC_10_BUTTON_SOURCE_CUSTOM,
                         LNG_COPY_LIST_OF_DESTINATION_FOLDERS,
                         IDC_10_STATIC_01,
                         LNG_COPY_COPY_ONLY_NEW_AND_MODIFIED_FILES,
                         IDC_10_CHECK_ONLY_NEW_MODIFIED,
                         LNG_COPY_COPY_ALL_FILES_EVERY,
                         IDC_10_STATIC_04,
                         //	LNG_COPY_KEEP_ONLY_AND_DELETE_OLDEST, IDC_10_CHECK_KEEP_ONLY_LAST,
                         //	LNG_COPY_LAST_BACKUPS, IDC_10_STATIC_05,
                         //	LNG_COPY_COPY_FILE_FOLDER_ACCESS_RIGHTS, IDC_10_CHECK_COPY_ACCESS_RIGHTS,
                         LNG_SYNC_VERIFY_CONTENTS_BEFORE_SKIPPING_FILES,
                         IDC_COPY_VERIFY,
                         LNG_SYNC_ALLOW_UNENCRYPTED_COPIES_OF_ENCRYPTED_FILES,
                         IDC_COPY_ALLOW_DECRYPTED,
                         0};

DWORD g_tool_tips010[] = {LNG_TOOLTIP_COMMON_HELP_BUTTON,
                          IDC_10_BUTTON_HELP,
                          LNG_TOOLTIP_COPY_ADD_FOLDER,
                          IDC_10_BUTTON_SOURCE_ADD,
                          LNG_TOOLTIP_COPY_EDIT_FOLDER,
                          IDC_10_BUTTON_SOURCE_EDIT,
                          LNG_TOOLTIP_COPY_DELETE_FOLDER,
                          IDC_10_BUTTON_SOURCE_DELETE,
                          LNG_TOOLTIP_COPY_ADD_FOLDER,
                          IDC_10_BUTTON_DESTINATION_ADD,
                          LNG_TOOLTIP_COPY_ADD_DYNAMIC_FOLDER,
                          IDC_10_BUTTON_DESTINATION_ADD_DYNAMIC,
                          LNG_TOOLTIP_COPY_EDIT_FOLDER,
                          IDC_10_BUTTON_DESTINATION_EDIT,
                          LNG_TOOLTIP_COPY_DELETE_FOLDER,
                          IDC_10_BUTTON_DESTINATION_DELETE,
                          //	0xB004, IDC_10_CHECK_KEEP_ONLY_LAST,
                          //	0xB004, IDC_10_EDIT_COPIES,
                          0};

ActionCopyDialog::ActionCopyDialog(ActionCopyPointer folder, CWnd* parent_window /*=NULL*/)
    : ActionDialog(DO_NOT_USE_INFO, folder, ActionCopyDialog::IDD, parent_window) {
  SetWindowSettingsStructure(&Core()->GetWindowsSet()->action_copy_editor_);
  tool_tips_ = g_tool_tips010;

  //{{AFX_DATA_INIT(ActionCopyDialog)
  //}}AFX_DATA_INIT

  action_ = folder;

  only_new_modified_ = action_->GetOptionOnlyNewAndModified();
  verify_ = action_->GetVerifyContents();
  allow_decrypted_ = action_->GetAllowDecryptedDestination();
  full_every_value_ = action_->GetOptionCopyFullSourceEveryValue();
}

void ActionCopyDialog::DoDataExchange(CDataExchange* data_exchange) {
  ActionDialog::DoDataExchange(data_exchange);
  //{{AFX_DATA_MAP(ActionCopyDialog)
  DDX_Control(data_exchange, IDC_10_CHECK_ONLY_NEW_MODIFIED, only_new_button_);
  DDX_Control(data_exchange, IDC_10_COMBO_FULL_TYPE, combo_box_full_type_);
  DDX_Control(data_exchange, IDC_10_BUTTON_HELP, button_help10_);
  DDX_Control(data_exchange, IDC_10_LIST_SOURCE, list_source_);
  DDX_Control(data_exchange, IDC_10_LIST_DESTINATION, list_destination_);
  DDX_Check(data_exchange, IDC_10_CHECK_ONLY_NEW_MODIFIED, only_new_modified_);
  DDX_Check(data_exchange, IDC_COPY_VERIFY, verify_);
  DDX_Check(data_exchange, IDC_COPY_ALLOW_DECRYPTED, allow_decrypted_);
  DDX_Text(data_exchange, IDC_10_EDIT_FULL_VALUE, full_every_value_);
  DDV_MinMaxDWord(data_exchange, full_every_value_, 0, 1048576);
  //}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(ActionCopyDialog, ActionDialog)
//{{AFX_MSG_MAP(ActionCopyDialog)
ON_BN_CLICKED(IDC_10_BUTTON_DESTINATION_ADD, &ActionCopyDialog::DestinationAdd)
ON_BN_CLICKED(IDC_10_BUTTON_SOURCE_ADD, &ActionCopyDialog::SourceAdd)
ON_BN_CLICKED(IDC_10_BUTTON_SOURCE_EDIT, &ActionCopyDialog::SourceFolderEdit)
ON_NOTIFY(NM_DBLCLK, IDC_10_LIST_SOURCE, &ActionCopyDialog::DblClickListSource)
ON_NOTIFY(NM_DBLCLK, IDC_10_LIST_DESTINATION, &ActionCopyDialog::DblClickListDestination)
ON_BN_CLICKED(IDC_10_BUTTON_SOURCE_DELETE, &ActionCopyDialog::SourceDelete)
ON_BN_CLICKED(IDC_10_BUTTON_DESTINATION_DELETE, &ActionCopyDialog::DestinationDelete)
ON_BN_CLICKED(IDC_10_BUTTON_HELP, &ActionCopyDialog::OnButtonHelp)
ON_BN_CLICKED(IDC_10_BUTTON_DESTINATION_ADD_DYNAMIC, &ActionCopyDialog::DestinationAddDynamic)
ON_BN_CLICKED(IDC_10_BUTTON_DESTINATION_EDIT, &ActionCopyDialog::DestinationEdit)
ON_NOTIFY(LVN_ITEMCHANGED, IDC_10_LIST_DESTINATION, &ActionCopyDialog::OnChangeDestination)
ON_NOTIFY(LVN_ITEMCHANGED, IDC_10_LIST_SOURCE, &ActionCopyDialog::OnChangeSource)
ON_BN_CLICKED(IDC_10_BUTTON_SOURCE_CUSTOM, &ActionCopyDialog::OnButtonSourceCustom)
ON_NOTIFY(NM_RCLICK, IDC_10_LIST_SOURCE, &ActionCopyDialog::OnRclickListSource)
ON_NOTIFY(NM_RCLICK, IDC_10_LIST_DESTINATION, &ActionCopyDialog::OnRclickListDestination)
//}}AFX_MSG_MAP
END_MESSAGE_MAP()

BOOL ActionCopyDialog::OnInitDialog() {
  ActionDialog::OnInitDialog();

  Core()->GetLanguage()->OnInitWindow(this, g_controls010);

  action_->GetSourceFolders()->AddListCtrlColumns(&list_source_, TRUE);
  action_->GetSourceFolders()->AddItemsToListCtrl(&list_source_);

  action_->GetDestinationFolders()->AddListCtrlColumns(&list_destination_, TRUE);
  action_->GetDestinationFolders()->AddItemsToListCtrl(&list_destination_);

  button_help10_.SetIcon(IDI_ICON_HELP_SMALL);


  Core()->GetLanguage()->GetCombobox(LNG_GROUP_FULL_BACKUP_UNITS, &combo_box_full_type_);

  // dependent checks
  //	m_ctrlCopyEvenIfUnchanged.AddControlToList( IDC_10_CHECK_ONLY_NEW_MODIFIED );

  only_new_button_.AddControlToList(IDC_10_EDIT_FULL_VALUE);
  only_new_button_.AddControlToList(IDC_10_COMBO_FULL_TYPE);
  only_new_button_.AddControlToList(IDC_10_STATIC_04);
  only_new_button_.SetCheck(only_new_modified_ ? 1 : 0);

  combo_box_full_type_.SetCurSel(action_->GetOptionCopyFullSourceEveryType());

  //	m_ctrlCopyEvenIfUnchanged.SetMonitorAdvButtonsInside( TRUE );
  //	m_ctrlCopyEvenIfUnchanged.SetCheck( m_boolCopyEvenIfUnchanged ? 1 : 0  );
  // checks


  ChangeDestinationSelection();
  ChangeSourceSelection();


  return TRUE;
}

void ActionCopyDialog::DestinationAdd() {
  action_->GetDestinationFolders()->AddNew(TYPE_FOLDER, 1, &list_destination_);
}

void ActionCopyDialog::SourceAdd() {
  action_->GetSourceFolders()->AddNew(TYPE_FOLDER, 1, &list_source_);
}

void ActionCopyDialog::OnButtonSourceCustom() {
  action_->GetSourceFolders()->AddNew(TYPE_FOLDER_CUSTOM, 1, &list_source_);
}

void ActionCopyDialog::SourceFolderEdit() {
  if (((GetKeyState(VK_LSHIFT) & 0x8000) == 0x8000) || ((GetKeyState(VK_RSHIFT) & 0x8000) == 0x8000)) {
    action_->GetSourceFolders()->EditEntry(&list_source_, 1);
  } else {
    action_->GetSourceFolders()->EditEntry(&list_source_, 0);
  }
}

void ActionCopyDialog::OnOK() {
  if (CheckAndSaveAlias()) {
    action_->SetOptionOnlyNewAndModified(only_new_modified_);
    action_->SetVerifyContents(verify_);
    action_->SetAllowDecryptedDestination(allow_decrypted_);
    action_->SetOptionCopyFullSourceEveryType(combo_box_full_type_.GetCurSel());
    action_->SetOptionCopyFullSourceEveryValue(full_every_value_);

    ActionDialog::OnOK();
  }
}

void ActionCopyDialog::DblClickListSource(NMHDR* /*pNMHDR*/, LRESULT* result) {
  SourceFolderEdit();
  *result = 0;
}

void ActionCopyDialog::DblClickListDestination(NMHDR* /*pNMHDR*/, LRESULT* result) {
  DestinationEdit();
  *result = 0;
}

void ActionCopyDialog::SourceDelete() {
  action_->GetSourceFolders()->DeleteEntryPlus(&list_source_);
}

void ActionCopyDialog::DestinationDelete() {
  action_->GetDestinationFolders()->DeleteEntryPlus(&list_destination_);
}

void ActionCopyDialog::OnButtonHelp() {
  ShellExecute(GetDesktopWindow()->m_hWnd,
               _T( "open" ),
               _T( "HH.EXE" ),
               _T( "ms-its:backuptime.chm::/html/action-copy.html" ),
               NULL,
               SW_SHOWDEFAULT);
}

void ActionCopyDialog::DestinationAddDynamic() {
  action_->GetDestinationFolders()->AddNew(TYPE_FOLDER_DYNAMIC, 1, &list_destination_);
}

void ActionCopyDialog::DestinationEdit() {
  if (((GetKeyState(VK_LSHIFT) & 0x8000) == 0x8000) || ((GetKeyState(VK_RSHIFT) & 0x8000) == 0x8000)) {
    action_->GetDestinationFolders()->EditEntry(&list_destination_, 0);
  } else {
    action_->GetDestinationFolders()->EditEntry(&list_destination_, 1);
  }
}

void ActionCopyDialog::OnChangeDestination(NMHDR* /*pNMHDR*/, LRESULT* result) {
  ChangeDestinationSelection();
  *result = 0;
}

void ActionCopyDialog::ChangeDestinationSelection() {
  BOOL enable_delete = FALSE;
  EntryPointer entry = action_->GetDestinationFolders()->GetEntryFromList(&list_destination_);
  if (entry != NULL) {
    enable_delete = TRUE;
  }
  EnableControl(enable_delete, IDC_10_BUTTON_DESTINATION_EDIT);
  EnableControl(enable_delete, IDC_10_BUTTON_DESTINATION_DELETE);
}

void ActionCopyDialog::ChangeSourceSelection() {
  BOOL enable_edit_delete = FALSE;
  EntryPointer entry = action_->GetSourceFolders()->GetEntryFromList(&list_source_);
  if (entry != NULL) {
    enable_edit_delete = TRUE;
  }
  EnableControl(enable_edit_delete, IDC_10_BUTTON_SOURCE_EDIT);
  EnableControl(enable_edit_delete, IDC_10_BUTTON_SOURCE_DELETE);
}

void ActionCopyDialog::OnChangeSource(NMHDR* /*pNMHDR*/, LRESULT* result) {
  ChangeSourceSelection();
  *result = 0;
}

void ActionCopyDialog::OnRclickListSource(NMHDR* /*pNMHDR*/, LRESULT* result) {
  action_->GetSourceFolders()->ContextMenu(&list_source_, this);
  *result = 0;
}

void ActionCopyDialog::OnRclickListDestination(NMHDR* /*pNMHDR*/, LRESULT* result) {
  action_->GetDestinationFolders()->ContextMenu(&list_destination_, this);
  *result = 0;
}

void ActionCopyDialog::ReCalculateLayout() {
  int horizontal_offset, vertical_offset;
  GetNewOffset(horizontal_offset, vertical_offset);

  MoveSizeLeft(IDC_10_BUTTON_HELP, horizontal_offset);
  MoveSizeSize(IDC_10_LIST_SOURCE, horizontal_offset, vertical_offset);
  MoveSizeTopWidth(IDC_10_STATIC_01, vertical_offset, horizontal_offset);
  MoveSizeTopWidth(IDC_10_LIST_DESTINATION, vertical_offset, horizontal_offset);
  MoveSizeTop(IDC_10_BUTTON_DESTINATION_ADD, vertical_offset);
  MoveSizeTop(IDC_10_BUTTON_DESTINATION_ADD_DYNAMIC, vertical_offset);
  MoveSizeTop(IDC_10_BUTTON_DESTINATION_EDIT, vertical_offset);
  MoveSizeTop(IDC_10_BUTTON_DESTINATION_DELETE, vertical_offset);
  MoveSizeTopWidth(IDC_10_STATIC_SEPARATOR1, vertical_offset, horizontal_offset);
  MoveSizeTopWidth(IDC_10_STATIC_SEPARATOR2, vertical_offset, horizontal_offset);
  MoveSizeTop(IDC_10_STATIC_02, vertical_offset);
  MoveSizeTop(IDC_10_STATIC_03, vertical_offset);
  //	MoveSizeTop( IDC_10_CHECK_COPY_ACCESS_RIGHTS , l_intDy );

  //	MoveSizeTop( IDC_10_CHECK_COPY_ALL, l_intDy );
  MoveSizeTop(IDC_10_CHECK_ONLY_NEW_MODIFIED, vertical_offset);
  MoveSizeTopWidth(IDC_COPY_VERIFY, vertical_offset, horizontal_offset);
  MoveSizeTopWidth(IDC_COPY_ALLOW_DECRYPTED, vertical_offset, horizontal_offset);
  MoveSizeTop(IDC_10_STATIC_04, vertical_offset);
  MoveSizeTop(IDC_10_EDIT_FULL_VALUE, vertical_offset);
  MoveSizeTop(IDC_10_COMBO_FULL_TYPE, vertical_offset);
  //	MoveSizeTop( IDC_10_CHECK_KEEP_ONLY_LAST, l_intDy );
  //	MoveSizeTop( IDC_10_EDIT_KEEP_ONLY_VALUE, l_intDy );
  //	MoveSizeTop( IDC_10_STATIC_05, l_intDy );


  MoveSizeTopWidth(IDC_EDIT_ALIAS, vertical_offset, horizontal_offset);
  MoveSizeTopWidth(IDC_EDIT_DESCRIPTION, vertical_offset, horizontal_offset);
  MoveSizePos(IDOK, horizontal_offset, vertical_offset);
  MoveSizePos(IDCANCEL, horizontal_offset, vertical_offset);

  //	MoveSizeTopWidth( IDC_10_CHECK_KEEPLAST , l_intDy , l_intDx );
  //	MoveSizePos( IDC_10_EDIT_COPIES , l_intDx, l_intDy );
  //	MoveSizePos( IDC_10_STATIC_KEEPLAST , l_intDx, l_intDy );


  InvalidateAllControls();
}
