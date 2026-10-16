// Document modified at : Sunday, January 24, 2010 4:00:07 AM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"

#include "action_delete_dialog.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif


DWORD g_controls018[] = {LNG_DELETE_LIST_OF_SOURCE_FOLDERS_FOR_CLEANING_DELETION,
                         IDC_18_STATIC_00,
                         LNG_DELETE_DELETE_FOLDERS,
                         IDC_18_CHECK_DELETE_FOLDERS,
                         LNG_DELETE_DELETE_READ_ONLY_ITEMS,
                         IDC_18_CHECK_DELETE_READONLY,
                         LNG_COMMON_OK,
                         IDOK,
                         LNG_COMMON_CANCEL,
                         IDCANCEL,
                         LNG_COMMON_ALIAS,
                         IDC_18_STATIC_01,
                         LNG_COMMON_DESCRIPTION,
                         IDC_18_STATIC_02,
                         LNG_COMMON_ADD,
                         IDC_18_BUTTON_SOURCE_ADD,
                         LNG_COMMON_DELETE,
                         IDC_18_BUTTON_SOURCE_DELETE,
                         LNG_COMMON_SET_UP,
                         IDC_18_BUTTON_SOURCE_EDIT,
                         LNG_COMMON_ADD_CUSTOM,
                         IDC_18_BUTTON_SOURCE_CUSTOM,
                         0};

DWORD g_tool_tips018[] = {
    LNG_TOOLTIP_COMMON_HELP_BUTTON, IDC_18_BUTTON_HELP, LNG_TOOLTIP_DELETE_DELETE_ALL_EMPTY_FOLDERS_TOO, IDC_18_CHECK_DELETE_FOLDERS, 0};

ActionDeleteDialog::ActionDeleteDialog(ActionDeletePointer action, CWnd* parent_window /*=NULL*/)
    : ActionDialog(DO_NOT_USE_INFO, action, ActionDeleteDialog::IDD, parent_window) {
  SetWindowSettingsStructure(&Core()->GetWindowsSet()->action_delete_editor_);
  action_ = action;
  tool_tips_ = g_tool_tips018;
  //{{AFX_DATA_INIT(ActionDeleteDialog)
  //}}AFX_DATA_INIT
  delete_folders_ = action_->GetOptionDeleteFolders();
  delete_read_only_ = action_->GetOptionDeleteReadOnly();
}

void ActionDeleteDialog::DoDataExchange(CDataExchange* data_exchange) {
  ActionDialog::DoDataExchange(data_exchange);
  //{{AFX_DATA_MAP(ActionDeleteDialog)
  DDX_Control(data_exchange, IDC_18_LIST_SOURCE, list_source_);
  DDX_Control(data_exchange, IDC_18_BUTTON_HELP, button_help18_);
  DDX_Check(data_exchange, IDC_18_CHECK_DELETE_FOLDERS, delete_folders_);
  DDX_Check(data_exchange, IDC_18_CHECK_DELETE_READONLY, delete_read_only_);
  //}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(ActionDeleteDialog, ActionDialog)
//{{AFX_MSG_MAP(ActionDeleteDialog)
ON_BN_CLICKED(IDC_18_BUTTON_HELP, &ActionDeleteDialog::OnButtonHelp)
ON_NOTIFY(NM_DBLCLK, IDC_18_LIST_SOURCE, &ActionDeleteDialog::OnDblclkListSource)
ON_BN_CLICKED(IDC_18_BUTTON_SOURCE_ADD, &ActionDeleteDialog::OnSourceAdd)
ON_BN_CLICKED(IDC_18_BUTTON_SOURCE_EDIT, &ActionDeleteDialog::OnSourceEdit)
ON_BN_CLICKED(IDC_18_BUTTON_SOURCE_DELETE, &ActionDeleteDialog::OnSourceDelete)
ON_NOTIFY(LVN_ITEMCHANGED, IDC_18_LIST_SOURCE, &ActionDeleteDialog::OnItemchangedListSource)
ON_NOTIFY(NM_RCLICK, IDC_18_LIST_SOURCE, &ActionDeleteDialog::OnRclickListSource)
ON_BN_CLICKED(IDC_18_BUTTON_SOURCE_CUSTOM, &ActionDeleteDialog::OnAddSourceCustom)
//}}AFX_MSG_MAP
END_MESSAGE_MAP()

BOOL ActionDeleteDialog::OnInitDialog() {
  ActionDialog::OnInitDialog();

  Core()->GetLanguage()->OnInitWindow(this, g_controls018);

  action_->GetSourceFolders()->AddListCtrlColumns(&list_source_, TRUE);
  action_->GetSourceFolders()->AddItemsToListCtrl(&list_source_);

  button_help18_.SetIcon(IDI_ICON_HELP_SMALL);

  ChangeSourceSelection();

  return TRUE;
}

void ActionDeleteDialog::OnOK() {
  if (CheckAndSaveAlias()) {
    action_->SetOptionDeleteFolders(delete_folders_);
    action_->SetOptionDeleteReadOnly(delete_read_only_);

    ActionDialog::OnOK();
  }
}

void ActionDeleteDialog::OnDblclkListSource(NMHDR* /*pNMHDR*/, LRESULT* result) {
  OnSourceEdit();
  *result = 0;
}

void ActionDeleteDialog::OnSourceAdd() {
  action_->GetSourceFolders()->AddNew(TYPE_FOLDER, 1, &list_source_);
}

void ActionDeleteDialog::OnAddSourceCustom() {
  action_->GetSourceFolders()->AddNew(TYPE_FOLDER_CUSTOM, 1, &list_source_);
}

void ActionDeleteDialog::OnSourceEdit() {
  if (((GetKeyState(VK_LSHIFT) & 0x8000) == 0x8000) || ((GetKeyState(VK_RSHIFT) & 0x8000) == 0x8000)) {
    action_->GetSourceFolders()->EditEntry(&list_source_, 1);
  } else {
    action_->GetSourceFolders()->EditEntry(&list_source_, 0);
  }
}

void ActionDeleteDialog::OnSourceDelete() {
  action_->GetSourceFolders()->DeleteEntryPlus(&list_source_);
}

void ActionDeleteDialog::OnButtonHelp() {
  ShellExecute(GetDesktopWindow()->m_hWnd,
               _T( "open" ),
               _T( "HH.EXE" ),
               _T( "ms-its:backuptime.chm::/html/action-delete.html" ),
               NULL,
               SW_SHOWDEFAULT);
}

void ActionDeleteDialog::ChangeSourceSelection() {
  BOOL enable_edit_delete = FALSE;
  EntryPointer entry = action_->GetSourceFolders()->GetEntryFromList(&list_source_);
  if (entry != NULL) {
    enable_edit_delete = TRUE;
  }
  EnableControl(enable_edit_delete, IDC_18_BUTTON_SOURCE_EDIT);
  EnableControl(enable_edit_delete, IDC_18_BUTTON_SOURCE_DELETE);
}

void ActionDeleteDialog::OnItemchangedListSource(NMHDR* /*pNMHDR*/, LRESULT* result) {
  ChangeSourceSelection();
  *result = 0;
}

void ActionDeleteDialog::OnRclickListSource(NMHDR* /*pNMHDR*/, LRESULT* result) {
  action_->GetSourceFolders()->ContextMenu(&list_source_, this);
  *result = 0;
}

void ActionDeleteDialog::ReCalculateLayout() {
  int horizontal_offset, vertical_offset;
  GetNewOffset(horizontal_offset, vertical_offset);

  MoveSizeLeft(IDC_18_BUTTON_HELP, horizontal_offset);
  MoveSizeSize(IDC_18_LIST_SOURCE, horizontal_offset, vertical_offset);
  /*
    MoveSizeTop( IDC_10_BUTTON_DESTINATION_ADD , l_intDy );
    MoveSizeTop( IDC_10_BUTTON_DESTINATION_ADD_DYNAMIC , l_intDy );
    MoveSizeTop( IDC_10_BUTTON_DESTINATION_EDIT , l_intDy );
    MoveSizeTop( IDC_10_BUTTON_DESTINATION_DELETE , l_intDy );

  */
  MoveSizeTop(IDC_18_CHECK_DELETE_FOLDERS, vertical_offset);
  MoveSizeTop(IDC_18_CHECK_DELETE_READONLY, vertical_offset);
  MoveSizeTopWidth(IDC_18_STATIC_SEPARATOR1, vertical_offset, horizontal_offset);
  MoveSizeTopWidth(IDC_18_STATIC_SEPARATOR2, vertical_offset, horizontal_offset);
  MoveSizeTop(IDC_18_STATIC_01, vertical_offset);
  MoveSizeTop(IDC_18_STATIC_02, vertical_offset);
  MoveSizeTopWidth(IDC_EDIT_ALIAS, vertical_offset, horizontal_offset);
  MoveSizeTopWidth(IDC_EDIT_DESCRIPTION, vertical_offset, horizontal_offset);
  MoveSizePos(IDOK, horizontal_offset, vertical_offset);
  MoveSizePos(IDCANCEL, horizontal_offset, vertical_offset);

  InvalidateAllControls();
}
