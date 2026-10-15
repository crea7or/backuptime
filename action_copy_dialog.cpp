// Document modified at : Thursday, April 20, 2017 3:50:09 AM , by user : Pavel , from computer : CREA7OR
#include "stdafx.h"

#include "action_copy_dialog.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

#define THIS_WND 0x10

DWORD gControls010[] = {0x1000,
                        IDC_10_STATIC_00,
                        0x0200,
                        IDOK,
                        0x0201,
                        IDCANCEL,
                        0x0202,
                        IDC_10_STATIC_02,
                        0x0203,
                        IDC_10_STATIC_03,
                        0x0204,
                        IDC_10_BUTTON_SOURCE_ADD,
                        0x0205,
                        IDC_10_BUTTON_SOURCE_DELETE,
                        0x0206,
                        IDC_10_BUTTON_SOURCE_EDIT,
                        0x0204,
                        IDC_10_BUTTON_DESTINATION_ADD,
                        0x0205,
                        IDC_10_BUTTON_DESTINATION_DELETE,
                        0x0209,
                        IDC_10_BUTTON_DESTINATION_ADD_DYNAMIC,
                        0x0206,
                        IDC_10_BUTTON_DESTINATION_EDIT,
                        0x020D,
                        IDC_10_BUTTON_SOURCE_CUSTOM,
                        0x1001,
                        IDC_10_STATIC_01,
                        0x1002,
                        IDC_10_CHECK_ONLY_NEW_MODIFIED,
                        0x1003,
                        IDC_10_STATIC_04,
                        //	0x1004, IDC_10_CHECK_KEEP_ONLY_LAST,
                        //	0x1005, IDC_10_STATIC_05,
                        //	0x1006, IDC_10_CHECK_COPY_ACCESS_RIGHTS,
                        0x4008,
                        IDC_COPY_VERIFY,
                        0x4009,
                        IDC_COPY_ALLOW_DECRYPTED,
                        0};

DWORD gToolTips010[] = {0xA000,
                        IDC_10_BUTTON_HELP,
                        0xB000,
                        IDC_10_BUTTON_SOURCE_ADD,
                        0xB001,
                        IDC_10_BUTTON_SOURCE_EDIT,
                        0xB002,
                        IDC_10_BUTTON_SOURCE_DELETE,
                        0xB000,
                        IDC_10_BUTTON_DESTINATION_ADD,
                        0xB003,
                        IDC_10_BUTTON_DESTINATION_ADD_DYNAMIC,
                        0xB001,
                        IDC_10_BUTTON_DESTINATION_EDIT,
                        0xB002,
                        IDC_10_BUTTON_DESTINATION_DELETE,
                        //	0xB004, IDC_10_CHECK_KEEP_ONLY_LAST,
                        //	0xB004, IDC_10_EDIT_COPIES,
                        0};

ActionCopyDialog::ActionCopyDialog(LPACTIONCOPY lp_ceFolder, CWnd* pParent /*=NULL*/)
    : ActionDialog(DO_NOT_USE_INFO, lp_ceFolder, ActionCopyDialog::IDD, pParent) {
  SetWindowSettingsStructure(&Core()->GetWindowsSet()->m_stActionCopyEditor);
  mp_dwordToolTips = gToolTips010;

  //{{AFX_DATA_INIT(ActionCopyDialog)
  //}}AFX_DATA_INIT

  mp_ceAction = lp_ceFolder;

  m_boolOnlyNewModified = mp_ceAction->GetOptionOnlyNewAndModified();
  verify_ = mp_ceAction->GetVerifyContents();
  allow_decrypted_ = mp_ceAction->GetAllowDecryptedDestination();
  m_dwordFullEveryValue = mp_ceAction->GetOptionCopyFullSourceEveryValue();
}

void ActionCopyDialog::DoDataExchange(CDataExchange* pDX) {
  ActionDialog::DoDataExchange(pDX);
  //{{AFX_DATA_MAP(ActionCopyDialog)
  DDX_Control(pDX, IDC_10_CHECK_ONLY_NEW_MODIFIED, m_ctrlOnlyNewButton);
  DDX_Control(pDX, IDC_10_COMBO_FULL_TYPE, m_ctrlComboBoxFullType);
  DDX_Control(pDX, IDC_10_BUTTON_HELP, m_ctrlButtonHelp10);
  DDX_Control(pDX, IDC_10_LIST_SOURCE, m_ctrlListSource);
  DDX_Control(pDX, IDC_10_LIST_DESTINATION, m_ctrlListDestination);
  DDX_Check(pDX, IDC_10_CHECK_ONLY_NEW_MODIFIED, m_boolOnlyNewModified);
  DDX_Check(pDX, IDC_COPY_VERIFY, verify_);
  DDX_Check(pDX, IDC_COPY_ALLOW_DECRYPTED, allow_decrypted_);
  DDX_Text(pDX, IDC_10_EDIT_FULL_VALUE, m_dwordFullEveryValue);
  DDV_MinMaxDWord(pDX, m_dwordFullEveryValue, 0, 1048576);
  //}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(ActionCopyDialog, ActionDialog)
//{{AFX_MSG_MAP(ActionCopyDialog)
ON_BN_CLICKED(IDC_10_BUTTON_DESTINATION_ADD, DestinationAdd)
ON_BN_CLICKED(IDC_10_BUTTON_SOURCE_ADD, SourceAdd)
ON_BN_CLICKED(IDC_10_BUTTON_SOURCE_EDIT, SourceFolderEdit)
ON_NOTIFY(NM_DBLCLK, IDC_10_LIST_SOURCE, DblClickListSource)
ON_NOTIFY(NM_DBLCLK, IDC_10_LIST_DESTINATION, DblClickListDestination)
ON_BN_CLICKED(IDC_10_BUTTON_SOURCE_DELETE, SourceDelete)
ON_BN_CLICKED(IDC_10_BUTTON_DESTINATION_DELETE, DestinationDelete)
ON_BN_CLICKED(IDC_10_BUTTON_HELP, OnButtonHelp)
ON_BN_CLICKED(IDC_10_BUTTON_DESTINATION_ADD_DYNAMIC, DestinationAddDynamic)
ON_BN_CLICKED(IDC_10_BUTTON_DESTINATION_EDIT, DestinationEdit)
ON_NOTIFY(LVN_ITEMCHANGED, IDC_10_LIST_DESTINATION, OnChangeDestination)
ON_NOTIFY(LVN_ITEMCHANGED, IDC_10_LIST_SOURCE, OnChangeSource)
ON_BN_CLICKED(IDC_10_BUTTON_SOURCE_CUSTOM, OnButtonSourceCustom)
ON_NOTIFY(NM_RCLICK, IDC_10_LIST_SOURCE, OnRclickListSource)
ON_NOTIFY(NM_RCLICK, IDC_10_LIST_DESTINATION, OnRclickListDestination)
//}}AFX_MSG_MAP
END_MESSAGE_MAP()

BOOL ActionCopyDialog::OnInitDialog() {
  ActionDialog::OnInitDialog();

  Core()->GetLanguage()->OnInitWindow(this, gControls010);

  mp_ceAction->GetSourceFolders()->AddListCtrlColumns(&m_ctrlListSource, TRUE);
  mp_ceAction->GetSourceFolders()->AddItemsToListCtrl(&m_ctrlListSource);

  mp_ceAction->GetDestinationFolders()->AddListCtrlColumns(&m_ctrlListDestination, TRUE);
  mp_ceAction->GetDestinationFolders()->AddItemsToListCtrl(&m_ctrlListDestination);

  m_ctrlButtonHelp10.SetIcon(IDI_ICON_HELP_SMALL);


  Core()->GetLanguage()->GetCombobox(0x89, &m_ctrlComboBoxFullType);

  // dependent checks
  //	m_ctrlCopyEvenIfUnchanged.AddControlToList( IDC_10_CHECK_ONLY_NEW_MODIFIED );

  m_ctrlOnlyNewButton.AddControlToList(IDC_10_EDIT_FULL_VALUE);
  m_ctrlOnlyNewButton.AddControlToList(IDC_10_COMBO_FULL_TYPE);
  m_ctrlOnlyNewButton.AddControlToList(IDC_10_STATIC_04);
  m_ctrlOnlyNewButton.SetCheck(m_boolOnlyNewModified ? 1 : 0);

  m_ctrlComboBoxFullType.SetCurSel(mp_ceAction->GetOptionCopyFullSourceEveryType());

  //	m_ctrlCopyEvenIfUnchanged.SetMonitorAdvButtonsInside( TRUE );
  //	m_ctrlCopyEvenIfUnchanged.SetCheck( m_boolCopyEvenIfUnchanged ? 1 : 0  );
  // checks


  ChangeDestinationSelection();
  ChangeSourceSelection();


  return TRUE;
}

void ActionCopyDialog::DestinationAdd() {
  mp_ceAction->GetDestinationFolders()->AddNew(TYPE_FOLDER, 1, &m_ctrlListDestination);
}

void ActionCopyDialog::SourceAdd() {
  mp_ceAction->GetSourceFolders()->AddNew(TYPE_FOLDER, 1, &m_ctrlListSource);
}

void ActionCopyDialog::OnButtonSourceCustom() {
  mp_ceAction->GetSourceFolders()->AddNew(TYPE_FOLDER_CUSTOM, 1, &m_ctrlListSource);
}

void ActionCopyDialog::SourceFolderEdit() {
  if (((GetKeyState(VK_LSHIFT) & 0x8000) == 0x8000) || ((GetKeyState(VK_RSHIFT) & 0x8000) == 0x8000)) {
    mp_ceAction->GetSourceFolders()->EditEntry(&m_ctrlListSource, 1);
  } else {
    mp_ceAction->GetSourceFolders()->EditEntry(&m_ctrlListSource, 0);
  }
}

void ActionCopyDialog::OnOK() {
  if (CheckAndSaveAlias()) {
    mp_ceAction->SetOptionOnlyNewAndModified(m_boolOnlyNewModified);
    mp_ceAction->SetVerifyContents(verify_);
    mp_ceAction->SetAllowDecryptedDestination(allow_decrypted_);
    mp_ceAction->SetOptionCopyFullSourceEveryType(m_ctrlComboBoxFullType.GetCurSel());
    mp_ceAction->SetOptionCopyFullSourceEveryValue(m_dwordFullEveryValue);

    ActionDialog::OnOK();
  }
}

void ActionCopyDialog::DblClickListSource(NMHDR* /*pNMHDR*/, LRESULT* pResult) {
  SourceFolderEdit();
  *pResult = 0;
}

void ActionCopyDialog::DblClickListDestination(NMHDR* /*pNMHDR*/, LRESULT* pResult) {
  DestinationEdit();
  *pResult = 0;
}

void ActionCopyDialog::SourceDelete() {
  mp_ceAction->GetSourceFolders()->DeleteEntryPlus(&m_ctrlListSource);
}

void ActionCopyDialog::DestinationDelete() {
  mp_ceAction->GetDestinationFolders()->DeleteEntryPlus(&m_ctrlListDestination);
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
  mp_ceAction->GetDestinationFolders()->AddNew(TYPE_FOLDER_DYNAMIC, 1, &m_ctrlListDestination);
}

void ActionCopyDialog::DestinationEdit() {
  if (((GetKeyState(VK_LSHIFT) & 0x8000) == 0x8000) || ((GetKeyState(VK_RSHIFT) & 0x8000) == 0x8000)) {
    mp_ceAction->GetDestinationFolders()->EditEntry(&m_ctrlListDestination, 0);
  } else {
    mp_ceAction->GetDestinationFolders()->EditEntry(&m_ctrlListDestination, 1);
  }
}

void ActionCopyDialog::OnChangeDestination(NMHDR* /*pNMHDR*/, LRESULT* pResult) {
  ChangeDestinationSelection();
  *pResult = 0;
}

void ActionCopyDialog::ChangeDestinationSelection() {
  BOOL l_boolEnableDelete = FALSE;
  LPENTRY entryPtr = mp_ceAction->GetDestinationFolders()->GetEntryFromList(&m_ctrlListDestination);
  if (entryPtr != NULL) {
    l_boolEnableDelete = TRUE;
  }
  EnableControl(l_boolEnableDelete, IDC_10_BUTTON_DESTINATION_EDIT);
  EnableControl(l_boolEnableDelete, IDC_10_BUTTON_DESTINATION_DELETE);
}

void ActionCopyDialog::ChangeSourceSelection() {
  BOOL l_boolEnableEditDelete = FALSE;
  LPENTRY entryPtr = mp_ceAction->GetSourceFolders()->GetEntryFromList(&m_ctrlListSource);
  if (entryPtr != NULL) {
    l_boolEnableEditDelete = TRUE;
  }
  EnableControl(l_boolEnableEditDelete, IDC_10_BUTTON_SOURCE_EDIT);
  EnableControl(l_boolEnableEditDelete, IDC_10_BUTTON_SOURCE_DELETE);
}

void ActionCopyDialog::OnChangeSource(NMHDR* /*pNMHDR*/, LRESULT* pResult) {
  ChangeSourceSelection();
  *pResult = 0;
}

void ActionCopyDialog::OnRclickListSource(NMHDR* /*pNMHDR*/, LRESULT* pResult) {
  mp_ceAction->GetSourceFolders()->ContextMenu(&m_ctrlListSource, this);
  *pResult = 0;
}

void ActionCopyDialog::OnRclickListDestination(NMHDR* /*pNMHDR*/, LRESULT* pResult) {
  mp_ceAction->GetDestinationFolders()->ContextMenu(&m_ctrlListDestination, this);
  *pResult = 0;
}

void ActionCopyDialog::ReCalculateLayout() {
  int l_intDx, l_intDy;
  GetNewOffset(l_intDx, l_intDy);

  MoveSizeLeft(IDC_10_BUTTON_HELP, l_intDx);
  MoveSizeSize(IDC_10_LIST_SOURCE, l_intDx, l_intDy);
  MoveSizeTopWidth(IDC_10_STATIC_01, l_intDy, l_intDx);
  MoveSizeTopWidth(IDC_10_LIST_DESTINATION, l_intDy, l_intDx);
  MoveSizeTop(IDC_10_BUTTON_DESTINATION_ADD, l_intDy);
  MoveSizeTop(IDC_10_BUTTON_DESTINATION_ADD_DYNAMIC, l_intDy);
  MoveSizeTop(IDC_10_BUTTON_DESTINATION_EDIT, l_intDy);
  MoveSizeTop(IDC_10_BUTTON_DESTINATION_DELETE, l_intDy);
  MoveSizeTopWidth(IDC_10_STATIC_SEPARATOR1, l_intDy, l_intDx);
  MoveSizeTopWidth(IDC_10_STATIC_SEPARATOR2, l_intDy, l_intDx);
  MoveSizeTop(IDC_10_STATIC_02, l_intDy);
  MoveSizeTop(IDC_10_STATIC_03, l_intDy);
  //	MoveSizeTop( IDC_10_CHECK_COPY_ACCESS_RIGHTS , l_intDy );

  //	MoveSizeTop( IDC_10_CHECK_COPY_ALL, l_intDy );
  MoveSizeTop(IDC_10_CHECK_ONLY_NEW_MODIFIED, l_intDy);
  MoveSizeTopWidth(IDC_COPY_VERIFY, l_intDy, l_intDx);
  MoveSizeTopWidth(IDC_COPY_ALLOW_DECRYPTED, l_intDy, l_intDx);
  MoveSizeTop(IDC_10_STATIC_04, l_intDy);
  MoveSizeTop(IDC_10_EDIT_FULL_VALUE, l_intDy);
  MoveSizeTop(IDC_10_COMBO_FULL_TYPE, l_intDy);
  //	MoveSizeTop( IDC_10_CHECK_KEEP_ONLY_LAST, l_intDy );
  //	MoveSizeTop( IDC_10_EDIT_KEEP_ONLY_VALUE, l_intDy );
  //	MoveSizeTop( IDC_10_STATIC_05, l_intDy );


  MoveSizeTopWidth(IDC_EDIT_ALIAS, l_intDy, l_intDx);
  MoveSizeTopWidth(IDC_EDIT_DESCRIPTION, l_intDy, l_intDx);
  MoveSizePos(IDOK, l_intDx, l_intDy);
  MoveSizePos(IDCANCEL, l_intDx, l_intDy);

  //	MoveSizeTopWidth( IDC_10_CHECK_KEEPLAST , l_intDy , l_intDx );
  //	MoveSizePos( IDC_10_EDIT_COPIES , l_intDx, l_intDy );
  //	MoveSizePos( IDC_10_STATIC_KEEPLAST , l_intDx, l_intDy );


  InvalidateAllControls();
}
