// Document modified at : Thursday, April 20, 2017 3:50:09 AM , by user : Pavel , from computer : CREA7OR
#include "stdafx.h"

#include "action_7zip_dialog.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif


DWORD g_controls016[] = {LNG_ARCHIVE_LIST_OF_SOURCE_FOLDERS_FOR_ARCHIVING,
                         IDC_16_STATIC_00,
                         LNG_COMMON_OK,
                         IDOK,
                         LNG_COMMON_CANCEL,
                         IDCANCEL,
                         LNG_COMMON_ALIAS,
                         IDC_16_STATIC_02,
                         LNG_COMMON_DESCRIPTION,
                         IDC_16_STATIC_03,
                         LNG_COMMON_ADD,
                         IDC_16_BUTTON_SOURCE_ADD,
                         LNG_COMMON_DELETE,
                         IDC_16_BUTTON_SOURCE_DELETE,
                         LNG_COMMON_SET_UP,
                         IDC_16_BUTTON_SOURCE_EDIT,
                         LNG_COMMON_ADD,
                         IDC_16_BUTTON_DESTINATION_ADD,
                         LNG_COMMON_DELETE,
                         IDC_16_BUTTON_DESTINATION_DELETE,
                         LNG_COMMON_ADD_DYNAMIC,
                         IDC_16_BUTTON_DESTINATION_ADD_DYNAMIC,
                         LNG_COMMON_SET_UP,
                         IDC_16_BUTTON_DESTINATION_EDIT,
                         LNG_COMMON_ADD_CUSTOM,
                         IDC_16_BUTTON_SOURCE_CUSTOM,
                         LNG_ARCHIVE_LIST_OF_DESTINATION_FOLDERS,
                         IDC_16_STATIC_01,
                         LNG_ARCHIVE_7ZIP_ARCHIVE_FILE_NAME,
                         IDC_16_STATIC_ZIP_NAME,
                         LNG_ARCHIVE_7ZIP_ARCHIVE_NAME_PREVIEW,
                         IDC_16_STATIC_ZIP_PREVIEW_TXT,
                         LNG_ARCHIVE_ARCHIVE_ONLY_NEW_AND_MODIFIED_FILES_FOLDERS,
                         IDC_16_CHECK_ONLY_NEW_MODIFIED,
                         LNG_ARCHIVE_ARCHIVE_ALL_FILES_EVERY,
                         IDC_16_STATIC_04,
                         //	LNG_ARCHIVE_KEEP_ONLY_AND_DELETE_OLDEST, IDC_16_CHECK_KEEP_ONLY_LAST,
                         //	LNG_ARCHIVE_LAST_ARCHIVES, IDC_16_STATIC_05,
                         0};

DWORD g_tool_tips016[] = {LNG_TOOLTIP_COMMON_HELP_BUTTON,
                          IDC_16_BUTTON_HELP,
                          LNG_TOOLTIP_COPY_ADD_FOLDER,
                          IDC_16_BUTTON_SOURCE_ADD,
                          LNG_TOOLTIP_COPY_EDIT_FOLDER,
                          IDC_16_BUTTON_SOURCE_EDIT,
                          LNG_TOOLTIP_COPY_DELETE_FOLDER,
                          IDC_16_BUTTON_SOURCE_DELETE,
                          LNG_TOOLTIP_COPY_ADD_FOLDER,
                          IDC_16_BUTTON_DESTINATION_ADD,
                          LNG_TOOLTIP_COPY_ADD_DYNAMIC_FOLDER,
                          IDC_16_BUTTON_DESTINATION_ADD_DYNAMIC,
                          LNG_TOOLTIP_COPY_EDIT_FOLDER,
                          IDC_16_BUTTON_DESTINATION_EDIT,
                          LNG_TOOLTIP_COPY_DELETE_FOLDER,
                          IDC_16_BUTTON_DESTINATION_DELETE,
                          0};

Action7zipDialog::Action7zipDialog(Action7zipPointer action, CWnd* parent_window /*=NULL*/)
    : ActionDialog(CLEAN_USE, action, Action7zipDialog::IDD, parent_window) {
  SetWindowSettingsStructure(&Core()->GetWindowsSet()->action7_zip_editor_);
  tool_tips_ = g_tool_tips016;
  //{{AFX_DATA_INIT(Action7zipDialog)
  //}}AFX_DATA_INIT
  action_ = action;

  only_new_modified_ = action_->GetOptionOnlyNewAndModified();
  full_every_value_ = action_->GetOptionCopyFullSourceEveryValue();
}

void Action7zipDialog::DoDataExchange(CDataExchange* data_exchange) {
  ActionDialog::DoDataExchange(data_exchange);
  //{{AFX_DATA_MAP(Action7zipDialog)
  DDX_Control(data_exchange, IDC_16_CHECK_ONLY_NEW_MODIFIED, only_new_button_);
  DDX_Control(data_exchange, IDC_16_COMBO_FULL_TYPE, combo_box_full_type_);
  DDX_Check(data_exchange, IDC_16_CHECK_ONLY_NEW_MODIFIED, only_new_modified_);
  DDX_Text(data_exchange, IDC_16_EDIT_FULL_VALUE, full_every_value_);
  DDV_MinMaxDWord(data_exchange, full_every_value_, 0, 1048576);
  DDX_Control(data_exchange, IDC_16_BUTTON_HELP, button_help16_);
  DDX_Control(data_exchange, IDC_16_LIST_SOURCE, list_source_);
  DDX_Control(data_exchange, IDC_16_LIST_DESTINATION, list_destination_);
  //}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(Action7zipDialog, ActionDialog)
//{{AFX_MSG_MAP(Action7zipDialog)
ON_BN_CLICKED(IDC_16_BUTTON_DESTINATION_ADD, &Action7zipDialog::DestinationAdd)
ON_BN_CLICKED(IDC_16_BUTTON_SOURCE_ADD, &Action7zipDialog::SourceAdd)
ON_BN_CLICKED(IDC_16_BUTTON_SOURCE_EDIT, &Action7zipDialog::SourceFolderEdit)
ON_NOTIFY(NM_DBLCLK, IDC_16_LIST_SOURCE, &Action7zipDialog::DblClickListSource)
ON_NOTIFY(NM_DBLCLK, IDC_16_LIST_DESTINATION, &Action7zipDialog::DblClickListDestination)
ON_BN_CLICKED(IDC_16_BUTTON_SOURCE_DELETE, &Action7zipDialog::SourceDelete)
ON_BN_CLICKED(IDC_16_BUTTON_DESTINATION_DELETE, &Action7zipDialog::DestinationDelete)
ON_BN_CLICKED(IDC_16_BUTTON_HELP, &Action7zipDialog::OnButtonHelp)
ON_BN_CLICKED(IDC_16_BUTTON_DESTINATION_ADD_DYNAMIC, &Action7zipDialog::DestinationAddDynamic)
ON_BN_CLICKED(IDC_16_BUTTON_DESTINATION_EDIT, &Action7zipDialog::DestinationEdit)
ON_EN_CHANGE(IDC_EDIT_INFO, &Action7zipDialog::OnChangeZipName)
ON_NOTIFY(LVN_ITEMCHANGED, IDC_16_LIST_DESTINATION, &Action7zipDialog::OnChangeDestination)
ON_NOTIFY(LVN_ITEMCHANGED, IDC_16_LIST_SOURCE, &Action7zipDialog::OnChangeSource)
ON_BN_CLICKED(IDC_16_BUTTON_SOURCE_CUSTOM, &Action7zipDialog::OnButtonSourceCustom)
ON_NOTIFY(NM_RCLICK, IDC_16_LIST_SOURCE, &Action7zipDialog::OnRclickListSource)
ON_NOTIFY(NM_RCLICK, IDC_16_LIST_DESTINATION, &Action7zipDialog::OnRclickListDestination)
//}}AFX_MSG_MAP
END_MESSAGE_MAP()

BOOL Action7zipDialog::OnInitDialog() {
  ActionDialog::OnInitDialog();

  Core()->GetLanguage()->OnInitWindow(this, g_controls016);

  action_->GetSourceFolders()->AddListCtrlColumns(&list_source_, TRUE);
  action_->GetSourceFolders()->AddItemsToListCtrl(&list_source_);

  action_->GetDestinationFolders()->AddListCtrlColumns(&list_destination_, TRUE);
  action_->GetDestinationFolders()->AddItemsToListCtrl(&list_destination_);

  button_help16_.SetIcon(IDI_ICON_HELP_SMALL);

  Core()->GetLanguage()->GetCombobox(LNG_GROUP_FULL_BACKUP_UNITS, &combo_box_full_type_);

  // dependent checks
  //	m_ctrlCopyEvenIfUnchanged.AddControlToList( IDC_10_CHECK_ONLY_NEW_MODIFIED );

  only_new_button_.AddControlToList(IDC_16_EDIT_FULL_VALUE);
  only_new_button_.AddControlToList(IDC_16_COMBO_FULL_TYPE);
  only_new_button_.AddControlToList(IDC_16_STATIC_04);
  only_new_button_.SetCheck(only_new_modified_ ? 1 : 0);

  combo_box_full_type_.SetCurSel(action_->GetOptionCopyFullSourceEveryType());


  ChangeDestinationSelection();
  ChangeSourceSelection();
  ShowPreview();

  return TRUE;
}

void Action7zipDialog::ShowPreview() {
  UpdateData();
  CTime time;
  time = CTime::GetCurrentTime();
  CString preview = _T( " " ), configuration;
  configuration = time.Format(info_);
  CEFile::ReplaceBadSymbols(&configuration);
  preview += configuration;
  SetDlgItemText(IDC_16_STATIC_ZIP_PREVIEW, preview);
}

void Action7zipDialog::DestinationAdd() {
  action_->GetDestinationFolders()->AddNew(TYPE_FOLDER, 1, &list_destination_);
}

void Action7zipDialog::SourceAdd() {
  action_->GetSourceFolders()->AddNew(TYPE_FOLDER, 1, &list_source_);
}

void Action7zipDialog::SourceFolderEdit() {
  if (((GetKeyState(VK_LSHIFT) & 0x8000) == 0x8000) || ((GetKeyState(VK_RSHIFT) & 0x8000) == 0x8000)) {
    action_->GetSourceFolders()->EditEntry(&list_source_, 1);
  } else {
    action_->GetSourceFolders()->EditEntry(&list_source_, 0);
  }
}

void Action7zipDialog::OnOK() {
  if (CheckAndSaveAlias()) {
    action_->SetOptionOnlyNewAndModified(only_new_modified_);
    action_->SetOptionCopyFullSourceEveryType(combo_box_full_type_.GetCurSel());
    action_->SetOptionCopyFullSourceEveryValue(full_every_value_);

    ActionDialog::OnOK();
  }
}

void Action7zipDialog::DblClickListSource(NMHDR* /*pNMHDR*/, LRESULT* result) {
  SourceFolderEdit();
  *result = 0;
}

void Action7zipDialog::DblClickListDestination(NMHDR* /*pNMHDR*/, LRESULT* result) {
  DestinationEdit();
  *result = 0;
}

void Action7zipDialog::SourceDelete() {
  action_->GetSourceFolders()->DeleteEntryPlus(&list_source_);
}

void Action7zipDialog::DestinationDelete() {
  action_->GetDestinationFolders()->DeleteEntryPlus(&list_destination_);
}

void Action7zipDialog::OnButtonHelp() {
  ShellExecute(GetDesktopWindow()->m_hWnd,
               _T( "open" ),
               _T( "HH.EXE" ),
               _T( "ms-its:backuptime.chm::/html/action-7zip.html" ),
               NULL,
               SW_SHOWDEFAULT);
}

void Action7zipDialog::DestinationAddDynamic() {
  action_->GetDestinationFolders()->AddNew(TYPE_FOLDER_DYNAMIC, 1, &list_destination_);
}

void Action7zipDialog::DestinationEdit() {
  if (((GetKeyState(VK_LSHIFT) & 0x8000) == 0x8000) || ((GetKeyState(VK_RSHIFT) & 0x8000) == 0x8000)) {
    action_->GetDestinationFolders()->EditEntry(&list_destination_, 0);
  } else {
    action_->GetDestinationFolders()->EditEntry(&list_destination_, 1);
  }
}

void Action7zipDialog::OnChangeZipName() {
  ShowPreview();
}

void Action7zipDialog::OnChangeDestination(NMHDR* /*pNMHDR*/, LRESULT* result) {
  /*	NM_LISTVIEW* pNMListView = (NM_LISTVIEW*)pNMHDR;*/
  ChangeDestinationSelection();
  *result = 0;
}

void Action7zipDialog::ChangeDestinationSelection() {
  BOOL enable_delete = FALSE;
  EntryPointer entry = action_->GetDestinationFolders()->GetEntryFromList(&list_destination_);
  if (entry != NULL) {
    enable_delete = TRUE;
  }
  EnableControl(enable_delete, IDC_16_BUTTON_DESTINATION_EDIT);
  EnableControl(enable_delete, IDC_16_BUTTON_DESTINATION_DELETE);
}

void Action7zipDialog::ChangeSourceSelection() {
  BOOL enable_edit_delete = FALSE;
  EntryPointer entry = action_->GetDestinationFolders()->GetEntryFromList(&list_source_);
  if (entry != NULL) {
    enable_edit_delete = TRUE;
  }
  EnableControl(enable_edit_delete, IDC_16_BUTTON_SOURCE_EDIT);
  EnableControl(enable_edit_delete, IDC_16_BUTTON_SOURCE_DELETE);
}

void Action7zipDialog::OnChangeSource(NMHDR* /*pNMHDR*/, LRESULT* result) {
  ChangeSourceSelection();
  *result = 0;
}

void Action7zipDialog::OnButtonSourceCustom() {
  action_->GetSourceFolders()->AddNew(TYPE_FOLDER_CUSTOM, 1, &list_source_);
}

void Action7zipDialog::OnRclickListSource(NMHDR* /*pNMHDR*/, LRESULT* result) {
  action_->GetSourceFolders()->ContextMenu(&list_source_, this);
  *result = 0;
}

void Action7zipDialog::OnRclickListDestination(NMHDR* /*pNMHDR*/, LRESULT* result) {
  action_->GetDestinationFolders()->ContextMenu(&list_destination_, this);
  *result = 0;
}

void Action7zipDialog::ReCalculateLayout() {
  int horizontal_offset, vertical_offset;
  GetNewOffset(horizontal_offset, vertical_offset);

  MoveSizeLeft(IDC_16_BUTTON_HELP, horizontal_offset);
  MoveSizeSize(IDC_16_LIST_SOURCE, horizontal_offset, vertical_offset);
  MoveSizeTopWidth(IDC_16_STATIC_01, vertical_offset, horizontal_offset);
  MoveSizeTopWidth(IDC_16_LIST_DESTINATION, vertical_offset, horizontal_offset);
  MoveSizeTop(IDC_16_BUTTON_DESTINATION_ADD, vertical_offset);
  MoveSizeTop(IDC_16_BUTTON_DESTINATION_ADD_DYNAMIC, vertical_offset);
  MoveSizeTop(IDC_16_BUTTON_DESTINATION_EDIT, vertical_offset);
  MoveSizeTop(IDC_16_BUTTON_DESTINATION_DELETE, vertical_offset);

  MoveSizeTop(IDC_16_STATIC_ZIP_NAME, vertical_offset);
  MoveSizeTop(IDC_16_STATIC_ZIP_PREVIEW_TXT, vertical_offset);

  MoveSizeTopWidth(IDC_16_CHECK_ONLY_NEW_MODIFIED, vertical_offset, horizontal_offset);
  MoveSizeTop(IDC_16_EDIT_FULL_VALUE, vertical_offset);
  MoveSizeTop(IDC_16_COMBO_FULL_TYPE, vertical_offset);
  MoveSizeTopWidth(IDC_16_STATIC_04, vertical_offset, horizontal_offset);

  MoveSizeTopWidth(IDC_EDIT_INFO, vertical_offset, horizontal_offset);
  MoveSizeTopWidth(IDC_16_STATIC_ZIP_PREVIEW, vertical_offset, horizontal_offset);

  MoveSizeTopWidth(IDC_16_STATIC_SEPARATOR1, vertical_offset, horizontal_offset);
  MoveSizeTopWidth(IDC_16_STATIC_SEPARATOR2, vertical_offset, horizontal_offset);
  MoveSizeTop(IDC_16_STATIC_02, vertical_offset);
  MoveSizeTop(IDC_16_STATIC_03, vertical_offset);
  MoveSizeTopWidth(IDC_EDIT_ALIAS, vertical_offset, horizontal_offset);
  MoveSizeTopWidth(IDC_EDIT_DESCRIPTION, vertical_offset, horizontal_offset);
  MoveSizePos(IDOK, horizontal_offset, vertical_offset);
  MoveSizePos(IDCANCEL, horizontal_offset, vertical_offset);

  InvalidateAllControls();
}
