// Document modified at : Sunday, January 24, 2010 4:00:07 AM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"

#include "action_delete_dialog.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

#define THIS_WND 0x18

DWORD gControls018[] = {0x1800, IDC_18_STATIC_00,
                        0x1801, IDC_18_CHECK_DELETE_FOLDERS,
                        0x1802, IDC_18_CHECK_DELETE_READONLY,
                        0x0200, IDOK,
                        0x0201, IDCANCEL,
                        0x0202, IDC_18_STATIC_01,
                        0x0203, IDC_18_STATIC_02,
                        0x0204, IDC_18_BUTTON_SOURCE_ADD,
                        0x0205, IDC_18_BUTTON_SOURCE_DELETE,
                        0x0206, IDC_18_BUTTON_SOURCE_EDIT,
                        0x020D, IDC_18_BUTTON_SOURCE_CUSTOM,
                        0};

DWORD gToolTips018[] = {0xA000, IDC_18_BUTTON_HELP, 0xB200, IDC_18_CHECK_DELETE_FOLDERS, 0};

ActionDeleteDialog::ActionDeleteDialog(LPACTIONDELETE lp_ceAction, CWnd* pParent /*=NULL*/)
    : ActionDialog(DO_NOT_USE_INFO, lp_ceAction, ActionDeleteDialog::IDD, pParent) {
  SetWindowSettingsStructure(&Core()->GetWindowsSet()->m_stActionDeleteEditor);
  mp_ceAction = lp_ceAction;
  mp_dwordToolTips = gToolTips018;
  //{{AFX_DATA_INIT(ActionDeleteDialog)
  //}}AFX_DATA_INIT
  m_boolDeleteFolders = mp_ceAction->GetOptionDeleteFolders();
  m_boolDeleteReadOnly = mp_ceAction->GetOptionDeleteReadOnly();
}

void ActionDeleteDialog::DoDataExchange(CDataExchange* pDX) {
  ActionDialog::DoDataExchange(pDX);
  //{{AFX_DATA_MAP(ActionDeleteDialog)
  DDX_Control(pDX, IDC_18_LIST_SOURCE, m_ctrlListSource);
  DDX_Control(pDX, IDC_18_BUTTON_HELP, m_ctrlButtonHelp18);
  DDX_Check(pDX, IDC_18_CHECK_DELETE_FOLDERS, m_boolDeleteFolders);
  DDX_Check(pDX, IDC_18_CHECK_DELETE_READONLY, m_boolDeleteReadOnly);
  //}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(ActionDeleteDialog, ActionDialog)
//{{AFX_MSG_MAP(ActionDeleteDialog)
ON_BN_CLICKED(IDC_18_BUTTON_HELP, OnButtonHelp)
ON_NOTIFY(NM_DBLCLK, IDC_18_LIST_SOURCE, OnDblclkListSource)
ON_BN_CLICKED(IDC_18_BUTTON_SOURCE_ADD, OnSourceAdd)
ON_BN_CLICKED(IDC_18_BUTTON_SOURCE_EDIT, OnSourceEdit)
ON_BN_CLICKED(IDC_18_BUTTON_SOURCE_DELETE, OnSourceDelete)
ON_NOTIFY(LVN_ITEMCHANGED, IDC_18_LIST_SOURCE, OnItemchangedListSource)
ON_NOTIFY(NM_RCLICK, IDC_18_LIST_SOURCE, OnRclickListSource)
ON_BN_CLICKED(IDC_18_BUTTON_SOURCE_CUSTOM, OnAddSourceCustom)
//}}AFX_MSG_MAP
END_MESSAGE_MAP()

BOOL ActionDeleteDialog::OnInitDialog() {
  ActionDialog::OnInitDialog();

  Core()->GetLanguage()->OnInitWindow(this, gControls018);

  mp_ceAction->GetSourceFolders()->AddListCtrlColumns(&m_ctrlListSource, TRUE);
  mp_ceAction->GetSourceFolders()->AddItemsToListCtrl(&m_ctrlListSource);

  m_ctrlButtonHelp18.SetIcon(IDI_ICON_HELP_SMALL);

  ChangeSourceSelection();

  return TRUE;
}

void ActionDeleteDialog::OnOK() {
  if (CheckAndSaveAlias()) {
    mp_ceAction->SetOptionDeleteFolders(m_boolDeleteFolders);
    mp_ceAction->SetOptionDeleteReadOnly(m_boolDeleteReadOnly);

    ActionDialog::OnOK();
  }
}

void ActionDeleteDialog::OnDblclkListSource(NMHDR* /*pNMHDR*/, LRESULT* pResult) {
  OnSourceEdit();
  *pResult = 0;
}

void ActionDeleteDialog::OnSourceAdd() {
  mp_ceAction->GetSourceFolders()->AddNew(TYPE_FOLDER, 1, &m_ctrlListSource);
}

void ActionDeleteDialog::OnAddSourceCustom() {
  mp_ceAction->GetSourceFolders()->AddNew(TYPE_FOLDER_CUSTOM, 1, &m_ctrlListSource);
}

void ActionDeleteDialog::OnSourceEdit() {
  if (((GetKeyState(VK_LSHIFT) & 0x8000) == 0x8000) || ((GetKeyState(VK_RSHIFT) & 0x8000) == 0x8000)) {
    mp_ceAction->GetSourceFolders()->EditEntry(&m_ctrlListSource, 1);
  } else {
    mp_ceAction->GetSourceFolders()->EditEntry(&m_ctrlListSource, 0);
  }
}

void ActionDeleteDialog::OnSourceDelete() {
  mp_ceAction->GetSourceFolders()->DeleteEntryPlus(&m_ctrlListSource);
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
  BOOL l_boolEnableEditDelete = FALSE;
  LPENTRY entryPtr = mp_ceAction->GetSourceFolders()->GetEntryFromList(&m_ctrlListSource);
  if (entryPtr != NULL) {
    l_boolEnableEditDelete = TRUE;
  }
  EnableControl(l_boolEnableEditDelete, IDC_18_BUTTON_SOURCE_EDIT);
  EnableControl(l_boolEnableEditDelete, IDC_18_BUTTON_SOURCE_DELETE);
}

void ActionDeleteDialog::OnItemchangedListSource(NMHDR* /*pNMHDR*/, LRESULT* pResult) {
  ChangeSourceSelection();
  *pResult = 0;
}

void ActionDeleteDialog::OnRclickListSource(NMHDR* /*pNMHDR*/, LRESULT* pResult) {
  mp_ceAction->GetSourceFolders()->ContextMenu(&m_ctrlListSource, this);
  *pResult = 0;
}

void ActionDeleteDialog::ReCalculateLayout() {
  int l_intDx, l_intDy;
  GetNewOffset(l_intDx, l_intDy);

  MoveSizeLeft(IDC_18_BUTTON_HELP, l_intDx);
  MoveSizeSize(IDC_18_LIST_SOURCE, l_intDx, l_intDy);
  /*
    MoveSizeTop( IDC_10_BUTTON_DESTINATION_ADD , l_intDy );
    MoveSizeTop( IDC_10_BUTTON_DESTINATION_ADD_DYNAMIC , l_intDy );
    MoveSizeTop( IDC_10_BUTTON_DESTINATION_EDIT , l_intDy );
    MoveSizeTop( IDC_10_BUTTON_DESTINATION_DELETE , l_intDy );

  */
  MoveSizeTop(IDC_18_CHECK_DELETE_FOLDERS, l_intDy);
  MoveSizeTop(IDC_18_CHECK_DELETE_READONLY, l_intDy);
  MoveSizeTopWidth(IDC_18_STATIC_SEPARATOR1, l_intDy, l_intDx);
  MoveSizeTopWidth(IDC_18_STATIC_SEPARATOR2, l_intDy, l_intDx);
  MoveSizeTop(IDC_18_STATIC_01, l_intDy);
  MoveSizeTop(IDC_18_STATIC_02, l_intDy);
  MoveSizeTopWidth(IDC_EDIT_ALIAS, l_intDy, l_intDx);
  MoveSizeTopWidth(IDC_EDIT_DESCRIPTION, l_intDy, l_intDx);
  MoveSizePos(IDOK, l_intDx, l_intDy);
  MoveSizePos(IDCANCEL, l_intDx, l_intDy);

  InvalidateAllControls();
}
