// Document modified at : Sunday, October 16, 2016 2:22:31 AM , by user : Pavel , from computer : CREA7OR
#include "stdafx.h"

#include "folder_dialog.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif


DWORD g_controls009[] = {LNG_FOLDER_FOLDER_PATH,
                         IDC_09_STATIC_00,
                         LNG_COMMON_OK,
                         IDOK,
                         LNG_COMMON_CANCEL,
                         IDCANCEL,
                         LNG_COMMON_ADD,
                         IDC_09_BUTTON_ADD,
                         LNG_COMMON_DELETE,
                         IDC_09_BUTTON_DELETE,
                         LNG_COMMON_SET_UP,
                         IDC_09_BUTTON_SETUP,
                         LNG_FOLDER_INCLUDE_SUBFOLDERS,
                         IDC_09_CHECK_SUBFOLDERS,
                         LNG_FOLDER_ONLY_CONTENT_OF_THE_FOLDER,
                         IDC_09_CHECK_ONLY_CONTENT,
                         LNG_FOLDER_LIST_OF_THE_FILTERS,
                         IDC_09_STATIC_01,
                         LNG_FOLDER_WORK_MODE_FOR_FILTERS,
                         IDC_09_STATIC_02,
                         LNG_FOLDER_FILTER_SYSTEM_ITEMS,
                         IDC_09_CHECK_FILTER_SYSTEM_FILES,
                         LNG_FOLDER_FILTER_HIDDEN_ITEMS,
                         IDC_09_CHECK_FILTER_HIDDEN_FILES,
                         LNG_FOLDER_APPLY_FILTERS_TO_FOLDERS,
                         IDC_09_CHECK_FILTER_FOLDER_NAMES,
                         LNG_FOLDER_FILTER_SYMLINKS,
                         IDC_09_CHECK_FILTER_SYMLINKS,
                         0};

DWORD g_tool_tips009[] = {LNG_TOOLTIP_COMMON_HELP_BUTTON,
                          IDC_09_BUTTON_HELP,
                          LNG_TOOLTIP_FOLDER_ADD_FILTER,
                          IDC_09_BUTTON_ADD,
                          LNG_TOOLTIP_FOLDER_DELETE_FILTER,
                          IDC_09_BUTTON_DELETE,
                          LNG_TOOLTIP_FOLDER_SETUP_FILTER,
                          IDC_09_BUTTON_SETUP,
                          LNG_TOOLTIP_FOLDER_LIST_OF_THE_FILTERS,
                          IDC_09_LIST_FILTERS,
                          LNG_TOOLTIP_FOLDER_WORK_MODE_FOR_FILTERS,
                          IDC_09_COMBO_FILTER_MODE,
                          LNG_TOOLTIP_FOLDER_OPERATE_ONLY_WITH_THE_ITEMS_IN_THIS_FOLDER,
                          IDC_09_CHECK_ONLY_CONTENT,
                          LNG_TOOLTIP_FOLDER_INCLUDE_SUBFOLDERS,
                          IDC_09_CHECK_SUBFOLDERS,
                          0};

FolderDialog::FolderDialog(FilesFolderPointer folder, CWnd* parent_window /*=NULL*/) : CEResizeDialog(FolderDialog::IDD, parent_window) {
  SetWindowSettingsStructure(&Core()->GetWindowsSet()->folder_editor_);
  tool_tips_ = g_tool_tips009;
  //{{AFX_DATA_INIT( CEFolderDlg )
  //}}AFX_DATA_INIT
  original_ = folder;
  working_.reset(static_cast<FilesFolder*>(folder->GetNewCopy()));
  folder_ = working_.get();
  content_only_ = folder_->GetContent();
  sub_folders_ = folder_->GetSubFolders();

  filter_folders_ = folder_->GetFilters()->GetFlags()->GetFlag(enFILTERS_FOLDERS);
  filter_hidden_ = folder_->GetFilters()->GetFlags()->GetFlag(enFILTERS_HIDDEN);
  filter_system_ = folder_->GetFilters()->GetFlags()->GetFlag(enFILTERS_SYSTEM);
  filter_sym_links_ = folder_->GetFilters()->GetFlags()->GetFlag(enFILTERS_SYMLINK);
}

void FolderDialog::DoDataExchange(CDataExchange* data_exchange) {
  CEResizeDialog::DoDataExchange(data_exchange);
  //{{AFX_DATA_MAP( CEFolderDlg )
  DDX_Control(data_exchange, IDC_09_BUTTON_HELP, button_help09_);
  DDX_Control(data_exchange, IDC_09_COMBO_FILTER_MODE, combo_ctrl_);
  DDX_Control(data_exchange, IDC_09_LIST_FOLDER, folder_list_);
  DDX_Control(data_exchange, IDC_09_LIST_FILTERS, filters_list_);
  DDX_Check(data_exchange, IDC_09_CHECK_ONLY_CONTENT, content_only_);
  DDX_Check(data_exchange, IDC_09_CHECK_SUBFOLDERS, sub_folders_);
  DDX_Check(data_exchange, IDC_09_CHECK_FILTER_FOLDER_NAMES, filter_folders_);
  DDX_Check(data_exchange, IDC_09_CHECK_FILTER_HIDDEN_FILES, filter_hidden_);
  DDX_Check(data_exchange, IDC_09_CHECK_FILTER_SYSTEM_FILES, filter_system_);
  DDX_Check(data_exchange, IDC_09_CHECK_FILTER_SYMLINKS, filter_sym_links_);
  //}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(FolderDialog, CEResizeDialog)
//{{AFX_MSG_MAP( CEFolderDlg )
ON_BN_CLICKED(IDC_09_BUTTON_ADD, &FolderDialog::Add)
ON_BN_CLICKED(IDC_09_BUTTON_SETUP, &FolderDialog::Edit)
ON_BN_CLICKED(IDC_09_BUTTON_DELETE, &FolderDialog::Delete)
ON_NOTIFY(NM_DBLCLK, IDC_09_LIST_FILTERS, &FolderDialog::OnDblClickListFilters)
ON_CBN_SELCHANGE(IDC_09_COMBO_FILTER_MODE, &FolderDialog::OnSelChangeFilterMode)
ON_BN_CLICKED(IDC_09_BUTTON_HELP, &FolderDialog::OnButtonHelp)
ON_BN_CLICKED(IDC_09_CHECK_ONLY_CONTENT, &FolderDialog::OnCheckOnlyContent)
ON_BN_CLICKED(IDC_09_CHECK_SUBFOLDERS, &FolderDialog::OnCheckSubfolders)
ON_NOTIFY(LVN_ITEMCHANGED, IDC_09_LIST_FILTERS, &FolderDialog::OnItemchangedListFilters)
ON_NOTIFY(NM_DBLCLK, IDC_09_LIST_FOLDER, &FolderDialog::OnDblclkListFolder)
ON_BN_CLICKED(IDC_09_CHECK_FILTER_FOLDER_NAMES, &FolderDialog::OnCheckFilterFolderNames)
ON_BN_CLICKED(IDC_09_CHECK_FILTER_HIDDEN_FILES, &FolderDialog::OnCheckFilterHiddenFiles)
ON_BN_CLICKED(IDC_09_CHECK_FILTER_SYSTEM_FILES, &FolderDialog::OnCheckFilterSystemFiles)
ON_BN_CLICKED(IDC_09_CHECK_FILTER_SYMLINKS, &FolderDialog::OnCheckFilterSymLinks)
//}}AFX_MSG_MAP
END_MESSAGE_MAP()

BOOL FolderDialog::OnInitDialog() {
  CEResizeDialog::OnInitDialog();

  Core()->GetLanguage()->OnInitWindow(this, g_controls009);


  folders_.AddListCtrlColumns(&folder_list_, TRUE);
  folder_list_.CtrlAddItem(folder_);

  folder_->GetFilters()->AddListCtrlColumns(&filters_list_, TRUE);
  folder_->GetFilters()->AddItemsToListCtrl(&filters_list_);

  std::vector<CString> array;
  Core()->GetLanguage()->GetArray(LNG_GROUP_FILTER_MODES, &array);
  CEHelper::ArrayToCombo(&combo_ctrl_, &array);

  combo_ctrl_.SetCurSel(folder_->GetFilters()->GetMode());

  button_help09_.SetIcon(IDI_ICON_HELP_SMALL);

  ChangeFiltersSelection();

  return TRUE;
}

void FolderDialog::Add() {
  if (folder_->GetFilters()->AddNew(TYPE_FILTER, 0, &filters_list_)) {
    folder_->Calculate();
    folder_list_.RedrawItems(0, 1);
  }
}

void FolderDialog::Edit() {
  if (folder_->GetFilters()->EditEntry(&filters_list_)) {
    folder_->Calculate();
    folder_list_.RedrawItems(0, 1);
  }
}

void FolderDialog::Delete() {
  if (folder_->GetFilters()->DeleteEntryPlus(&filters_list_)) {
    folder_->Calculate();
    folder_list_.RedrawItems(0, 1);
  }
}

void FolderDialog::OnDblClickListFilters(NMHDR* /*pNMHDR*/, LRESULT* result) {
  Edit();
  *result = 0;
}

void FolderDialog::OnOK() {
  if (!UpdateData())
    return;
  folder_->GetFilters()->SetMode(combo_ctrl_.GetCurSel());
  folder_->SetContent(content_only_);
  folder_->SetSubFolders(sub_folders_);
  folder_->GetFilters()->GetFlags()->SetFlag(enFILTERS_FOLDERS, filter_folders_);
  folder_->GetFilters()->GetFlags()->SetFlag(enFILTERS_HIDDEN, filter_hidden_);
  folder_->GetFilters()->GetFlags()->SetFlag(enFILTERS_SYSTEM, filter_system_);
  folder_->GetFilters()->GetFlags()->SetFlag(enFILTERS_SYMLINK, filter_sym_links_);
  *original_ = *folder_;

  CEResizeDialog::OnOK();
}

void FolderDialog::OnSelChangeFilterMode() {
  folder_->GetFilters()->SetMode(combo_ctrl_.GetCurSel());
  folder_->Calculate();
  folder_list_.RedrawItems(0, 1);
}

void FolderDialog::OnButtonHelp() {
  ShellExecute(GetDesktopWindow()->m_hWnd,
               _T( "open" ),
               _T( "HH.EXE" ),
               _T( "ms-its:backuptime.chm::/html/folder-editor.html" ),
               NULL,
               SW_SHOWDEFAULT);
}

void FolderDialog::OnCheckOnlyContent() {
  UpdateData();
  folder_->SetContent(content_only_);
  folder_->Calculate();
  folder_list_.RedrawItems(0, 1);
}

void FolderDialog::OnCheckSubfolders() {
  UpdateData();
  folder_->SetSubFolders(sub_folders_);
  folder_->Calculate();
  folder_list_.RedrawItems(0, 1);
}

void FolderDialog::OnItemchangedListFilters(NMHDR* /*pNMHDR*/, LRESULT* result) {
  ChangeFiltersSelection();
  *result = 0;
}

void FolderDialog::ChangeFiltersSelection() {
  BOOL enable = FALSE;
  EntryPointer entry = folder_->GetFilters()->GetEntryFromList(&filters_list_);
  if (entry != NULL) {
    enable = TRUE;
  }
  EnableControl(enable, IDC_09_BUTTON_SETUP);
  EnableControl(enable, IDC_09_BUTTON_DELETE);
}

void FolderDialog::OnDblclkListFolder(NMHDR* /*pNMHDR*/, LRESULT* result) {
  folder_->Edit(1);
  folder_->Calculate();
  *result = 0;
}

void FolderDialog::ReCalculateLayout() {
  int horizontal_offset, vertical_offset;
  GetNewOffset(horizontal_offset, vertical_offset);

  MoveSizeWidth(IDC_09_LIST_FOLDER, horizontal_offset);
  MoveSizeSize(IDC_09_LIST_FILTERS, horizontal_offset, vertical_offset);
  MoveSizeTopWidth(IDC_09_COMBO_FILTER_MODE, vertical_offset, horizontal_offset);
  MoveSizeLeft(IDC_09_BUTTON_HELP, horizontal_offset);
  MoveSizeTopWidth(IDC_09_STATIC_SPLITTER, vertical_offset, horizontal_offset);
  MoveSizePos(IDOK, horizontal_offset, vertical_offset);
  MoveSizePos(IDCANCEL, horizontal_offset, vertical_offset);
  MoveSizeTop(IDC_09_STATIC_02, vertical_offset);
  MoveSizeTop(IDC_09_CHECK_FILTER_SYSTEM_FILES, vertical_offset);
  MoveSizeTop(IDC_09_CHECK_FILTER_HIDDEN_FILES, vertical_offset);
  MoveSizeTop(IDC_09_CHECK_FILTER_FOLDER_NAMES, vertical_offset);
  MoveSizeTop(IDC_09_CHECK_FILTER_SYMLINKS, vertical_offset);

  InvalidateAllControls();
}

void FolderDialog::OnCheckFilterFolderNames() {
  UpdateData();
  folder_->GetFilters()->GetFlags()->SetFlag(enFILTERS_FOLDERS, filter_folders_);
  folder_->Calculate();
  folder_list_.RedrawItems(0, 1);
}

void FolderDialog::OnCheckFilterSymLinks() {
  UpdateData();
  folder_->GetFilters()->GetFlags()->SetFlag(enFILTERS_SYMLINK, filter_sym_links_);
  folder_->Calculate();
  folder_list_.RedrawItems(0, 1);
}

void FolderDialog::OnCheckFilterHiddenFiles() {
  UpdateData();
  folder_->GetFilters()->GetFlags()->SetFlag(enFILTERS_HIDDEN, filter_hidden_);
  folder_->Calculate();
  folder_list_.RedrawItems(0, 1);
}

void FolderDialog::OnCheckFilterSystemFiles() {
  UpdateData();
  folder_->GetFilters()->GetFlags()->SetFlag(enFILTERS_SYSTEM, filter_system_);
  folder_->Calculate();
  folder_list_.RedrawItems(0, 1);
}
