// Document modified at : Sunday, October 16, 2016 2:22:31 AM , by user : Pavel , from computer : CREA7OR
#include "stdafx.h"

#include "folder_dialog.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

#define THIS_WND 0x09

DWORD gControls009[] = {0x0900, IDC_09_STATIC_00,
                        0x0200, IDOK,
                        0x0201, IDCANCEL,
                        0x0204, IDC_09_BUTTON_ADD,
                        0x0205, IDC_09_BUTTON_DELETE,
                        0x0206, IDC_09_BUTTON_SETUP,
                        0x0901, IDC_09_CHECK_SUBFOLDERS,
                        0x0902, IDC_09_CHECK_ONLY_CONTENT,
                        0x0903, IDC_09_STATIC_01,
                        0x0904, IDC_09_STATIC_02,
                        0x0905, IDC_09_CHECK_FILTER_SYSTEM_FILES,
                        0x0906, IDC_09_CHECK_FILTER_HIDDEN_FILES,
                        0x0907, IDC_09_CHECK_FILTER_FOLDER_NAMES,
                        0x0908, IDC_09_CHECK_FILTER_SYMLINKS,
                        0};

DWORD gToolTips009[] = {0xA000,
                        IDC_09_BUTTON_HELP,
                        0xA900,
                        IDC_09_BUTTON_ADD,
                        0xA901,
                        IDC_09_BUTTON_DELETE,
                        0xA902,
                        IDC_09_BUTTON_SETUP,
                        0xA903,
                        IDC_09_LIST_FILTERS,
                        0xA904,
                        IDC_09_COMBO_FILTER_MODE,
                        0xA905,
                        IDC_09_CHECK_ONLY_CONTENT,
                        0xA906,
                        IDC_09_CHECK_SUBFOLDERS,
                        0};

FolderDialog::FolderDialog(LPFOLDER lp_ceFolder, CWnd* pParent /*=NULL*/) : CEResizeDialog(FolderDialog::IDD, pParent) {
  SetWindowSettingsStructure(&Core()->GetWindowsSet()->m_stFolderEditor);
  mp_dwordToolTips = gToolTips009;
  //{{AFX_DATA_INIT( CEFolderDlg )
  //}}AFX_DATA_INIT
  original_ = lp_ceFolder;
  working_.reset(static_cast<FilesFolder*>(lp_ceFolder->GetNewCopy()));
  mp_ceFolder = working_.get();
  m_boolContentOnly = mp_ceFolder->GetContent();
  m_boolSubFolders = mp_ceFolder->GetSubFolders();

  m_boolFilterFolders = mp_ceFolder->GetFilters()->GetFlags()->GetFlag(enFILTERS_FOLDERS);
  m_boolFilterHidden = mp_ceFolder->GetFilters()->GetFlags()->GetFlag(enFILTERS_HIDDEN);
  m_boolFilterSystem = mp_ceFolder->GetFilters()->GetFlags()->GetFlag(enFILTERS_SYSTEM);
  m_boolFilterSymLinks = mp_ceFolder->GetFilters()->GetFlags()->GetFlag(enFILTERS_SYMLINK);
}

void FolderDialog::DoDataExchange(CDataExchange* pDX) {
  CEResizeDialog::DoDataExchange(pDX);
  //{{AFX_DATA_MAP( CEFolderDlg )
  DDX_Control(pDX, IDC_09_BUTTON_HELP, m_ctrlButtonHelp09);
  DDX_Control(pDX, IDC_09_COMBO_FILTER_MODE, m_mfcComboCtrl);
  DDX_Control(pDX, IDC_09_LIST_FOLDER, m_ctrlFolderList);
  DDX_Control(pDX, IDC_09_LIST_FILTERS, m_ctrlFiltersList);
  DDX_Check(pDX, IDC_09_CHECK_ONLY_CONTENT, m_boolContentOnly);
  DDX_Check(pDX, IDC_09_CHECK_SUBFOLDERS, m_boolSubFolders);
  DDX_Check(pDX, IDC_09_CHECK_FILTER_FOLDER_NAMES, m_boolFilterFolders);
  DDX_Check(pDX, IDC_09_CHECK_FILTER_HIDDEN_FILES, m_boolFilterHidden);
  DDX_Check(pDX, IDC_09_CHECK_FILTER_SYSTEM_FILES, m_boolFilterSystem);
  DDX_Check(pDX, IDC_09_CHECK_FILTER_SYMLINKS, m_boolFilterSymLinks);
  //}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(FolderDialog, CEResizeDialog)
//{{AFX_MSG_MAP( CEFolderDlg )
ON_BN_CLICKED(IDC_09_BUTTON_ADD, Add)
ON_BN_CLICKED(IDC_09_BUTTON_SETUP, Edit)
ON_BN_CLICKED(IDC_09_BUTTON_DELETE, Delete)
ON_NOTIFY(NM_DBLCLK, IDC_09_LIST_FILTERS, OnDblClickListFilters)
ON_CBN_SELCHANGE(IDC_09_COMBO_FILTER_MODE, OnSelChangeFilterMode)
ON_BN_CLICKED(IDC_09_BUTTON_HELP, OnButtonHelp)
ON_BN_CLICKED(IDC_09_CHECK_ONLY_CONTENT, OnCheckOnlyContent)
ON_BN_CLICKED(IDC_09_CHECK_SUBFOLDERS, OnCheckSubfolders)
ON_NOTIFY(LVN_ITEMCHANGED, IDC_09_LIST_FILTERS, OnItemchangedListFilters)
ON_NOTIFY(NM_DBLCLK, IDC_09_LIST_FOLDER, OnDblclkListFolder)
ON_BN_CLICKED(IDC_09_CHECK_FILTER_FOLDER_NAMES, OnCheckFilterFolderNames)
ON_BN_CLICKED(IDC_09_CHECK_FILTER_HIDDEN_FILES, OnCheckFilterHiddenFiles)
ON_BN_CLICKED(IDC_09_CHECK_FILTER_SYSTEM_FILES, OnCheckFilterSystemFiles)
ON_BN_CLICKED(IDC_09_CHECK_FILTER_SYMLINKS, OnCheckFilterSymLinks)
//}}AFX_MSG_MAP
END_MESSAGE_MAP()

BOOL FolderDialog::OnInitDialog() {
  CEResizeDialog::OnInitDialog();

  Core()->GetLanguage()->OnInitWindow(this, gControls009);


  m_ceFolders.AddListCtrlColumns(&m_ctrlFolderList, TRUE);
  m_ctrlFolderList.CtrlAddItem(mp_ceFolder);

  mp_ceFolder->GetFilters()->AddListCtrlColumns(&m_ctrlFiltersList, TRUE);
  mp_ceFolder->GetFilters()->AddItemsToListCtrl(&m_ctrlFiltersList);

  std::vector<CString> l_csaArray;
  Core()->GetLanguage()->GetArray(0x87, &l_csaArray);
  CEHelper::ArrayToCombo(&m_mfcComboCtrl, &l_csaArray);

  m_mfcComboCtrl.SetCurSel(mp_ceFolder->GetFilters()->GetMode());

  m_ctrlButtonHelp09.SetIcon(IDI_ICON_HELP_SMALL);

  ChangeFiltersSelection();

  return TRUE;
}

void FolderDialog::Add() {
  if (mp_ceFolder->GetFilters()->AddNew(TYPE_FILTER, 0, &m_ctrlFiltersList)) {
    mp_ceFolder->Calculate();
    m_ctrlFolderList.RedrawItems(0, 1);
  }
}

void FolderDialog::Edit() {
  if (mp_ceFolder->GetFilters()->EditEntry(&m_ctrlFiltersList)) {
    mp_ceFolder->Calculate();
    m_ctrlFolderList.RedrawItems(0, 1);
  }
}

void FolderDialog::Delete() {
  if (mp_ceFolder->GetFilters()->DeleteEntryPlus(&m_ctrlFiltersList)) {
    mp_ceFolder->Calculate();
    m_ctrlFolderList.RedrawItems(0, 1);
  }
}

void FolderDialog::OnDblClickListFilters(NMHDR* /*pNMHDR*/, LRESULT* pResult) {
  Edit();
  *pResult = 0;
}

void FolderDialog::OnOK() {
  if (!UpdateData())
    return;
  mp_ceFolder->GetFilters()->SetMode(m_mfcComboCtrl.GetCurSel());
  mp_ceFolder->SetContent(m_boolContentOnly);
  mp_ceFolder->SetSubFolders(m_boolSubFolders);
  mp_ceFolder->GetFilters()->GetFlags()->SetFlag(enFILTERS_FOLDERS, m_boolFilterFolders);
  mp_ceFolder->GetFilters()->GetFlags()->SetFlag(enFILTERS_HIDDEN, m_boolFilterHidden);
  mp_ceFolder->GetFilters()->GetFlags()->SetFlag(enFILTERS_SYSTEM, m_boolFilterSystem);
  mp_ceFolder->GetFilters()->GetFlags()->SetFlag(enFILTERS_SYMLINK, m_boolFilterSymLinks);
  *original_ = *mp_ceFolder;

  CEResizeDialog::OnOK();
}

void FolderDialog::OnSelChangeFilterMode() {
  mp_ceFolder->GetFilters()->SetMode(m_mfcComboCtrl.GetCurSel());
  mp_ceFolder->Calculate();
  m_ctrlFolderList.RedrawItems(0, 1);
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
  mp_ceFolder->SetContent(m_boolContentOnly);
  mp_ceFolder->Calculate();
  m_ctrlFolderList.RedrawItems(0, 1);
}

void FolderDialog::OnCheckSubfolders() {
  UpdateData();
  mp_ceFolder->SetSubFolders(m_boolSubFolders);
  mp_ceFolder->Calculate();
  m_ctrlFolderList.RedrawItems(0, 1);
}

void FolderDialog::OnItemchangedListFilters(NMHDR* /*pNMHDR*/, LRESULT* pResult) {
  ChangeFiltersSelection();
  *pResult = 0;
}

void FolderDialog::ChangeFiltersSelection() {
  BOOL l_boolEnable = FALSE;
  LPENTRY entryPtr = mp_ceFolder->GetFilters()->GetEntryFromList(&m_ctrlFiltersList);
  if (entryPtr != NULL) {
    l_boolEnable = TRUE;
  }
  EnableControl(l_boolEnable, IDC_09_BUTTON_SETUP);
  EnableControl(l_boolEnable, IDC_09_BUTTON_DELETE);
}

void FolderDialog::OnDblclkListFolder(NMHDR* /*pNMHDR*/, LRESULT* pResult) {
  mp_ceFolder->Edit(1);
  mp_ceFolder->Calculate();
  *pResult = 0;
}

void FolderDialog::ReCalculateLayout() {
  int l_intDx, l_intDy;
  GetNewOffset(l_intDx, l_intDy);

  MoveSizeWidth(IDC_09_LIST_FOLDER, l_intDx);
  MoveSizeSize(IDC_09_LIST_FILTERS, l_intDx, l_intDy);
  MoveSizeTopWidth(IDC_09_COMBO_FILTER_MODE, l_intDy, l_intDx);
  MoveSizeLeft(IDC_09_BUTTON_HELP, l_intDx);
  MoveSizeTopWidth(IDC_09_STATIC_SPLITTER, l_intDy, l_intDx);
  MoveSizePos(IDOK, l_intDx, l_intDy);
  MoveSizePos(IDCANCEL, l_intDx, l_intDy);
  MoveSizeTop(IDC_09_STATIC_02, l_intDy);
  MoveSizeTop(IDC_09_CHECK_FILTER_SYSTEM_FILES, l_intDy);
  MoveSizeTop(IDC_09_CHECK_FILTER_HIDDEN_FILES, l_intDy);
  MoveSizeTop(IDC_09_CHECK_FILTER_FOLDER_NAMES, l_intDy);
  MoveSizeTop(IDC_09_CHECK_FILTER_SYMLINKS, l_intDy);

  InvalidateAllControls();
}

void FolderDialog::OnCheckFilterFolderNames() {
  UpdateData();
  mp_ceFolder->GetFilters()->GetFlags()->SetFlag(enFILTERS_FOLDERS, m_boolFilterFolders);
  mp_ceFolder->Calculate();
  m_ctrlFolderList.RedrawItems(0, 1);
}

void FolderDialog::OnCheckFilterSymLinks() {
  UpdateData();
  mp_ceFolder->GetFilters()->GetFlags()->SetFlag(enFILTERS_SYMLINK, m_boolFilterSymLinks);
  mp_ceFolder->Calculate();
  m_ctrlFolderList.RedrawItems(0, 1);
}

void FolderDialog::OnCheckFilterHiddenFiles() {
  UpdateData();
  mp_ceFolder->GetFilters()->GetFlags()->SetFlag(enFILTERS_HIDDEN, m_boolFilterHidden);
  mp_ceFolder->Calculate();
  m_ctrlFolderList.RedrawItems(0, 1);
}

void FolderDialog::OnCheckFilterSystemFiles() {
  UpdateData();
  mp_ceFolder->GetFilters()->GetFlags()->SetFlag(enFILTERS_SYSTEM, m_boolFilterSystem);
  mp_ceFolder->Calculate();
  m_ctrlFolderList.RedrawItems(0, 1);
}
