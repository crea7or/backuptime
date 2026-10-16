// Document modified at : Monday, May 03, 2010 5:38:35 AM , by user : Pavel Sokolov , from computer : CREA7OR
// CESettingsDlg.cpp : implementation file
#include "stdafx.h"

#include "CESettingsDlg.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

#define THIS_WND 0x0C

DWORD gControls00C[] = {0x0C00, IDC_0C_CHECK_STARTUP,
                        0x0200, IDOK,
                        0x0201, IDCANCEL,
                        0x0C01, IDC_0C_CHECK_SYSTEM_TRAY,
                        0x0C02, IDC_0C_CHECK_RUN_MINIMISED,
                        0x0C03, IDC_0C_CHECK_ASK_FOR_EXIT,
                        0x0C04, IDC_0C_CHECK_SHOW_GRID,
                        0x0C05, IDC_0C_STATIC_LANGUAGE,
                        0x0C06, IDC_0C_CHECK_FOLDERS_SIZE,
                        0x0C07, IDC_0C_STATIC_LOG_SIZE,
                        0x0C08, IDC_0C_BEEP_ON_ERROR,
                        0x0C09, IDC_0C_BEEP_ON_SPEAKER,
                        0x0C0B, IDC_0C_CHECK_UPDATES,
                        0x0C0C, IDC_0C_CHECK_LOG_SUCCESS,
                        0};

DWORD gToolTips00C[] = {0xA000, IDC_0C_BUTTON_HELP, 0};

CESettingsDlg::CESettingsDlg(CWnd* pParent /*=NULL*/) : CEDialog(CESettingsDlg::IDD, pParent) {
  mp_dwordToolTips = gToolTips00C;
  //{{AFX_DATA_INIT(CESettingsDlg)
  //}}AFX_DATA_INIT
  checkFoldersSize = Core()->GetSystemSet()->checkFoldersSize;
  runMinimized = Core()->GetInterfaceSet()->runMinimized;
  listCtrlGrid = Core()->GetInterfaceSet()->listCtrlGrid;
  startAtBoot = Core()->GetInterfaceSet()->startAtBoot;
  systemTrayIcon = Core()->GetInterfaceSet()->systemTrayIcon;
  entriesInLog = Core()->GetSystemSet()->entriesInLog;
  askBeforeExit = Core()->GetInterfaceSet()->askBeforeExit;
  beepOnErrors = Core()->GetSystemSet()->beepOnErrors;
  beepOnSpeaker = Core()->GetSystemSet()->beepOnSpeaker;
  checkForUpdates = Core()->GetInterfaceSet()->checkForUpdates;
  includeCopiedFilesInLog = Core()->GetSystemSet()->includeCopiedFilesInLog;
}

void CESettingsDlg::DoDataExchange(CDataExchange* pDX) {
  CEDialog::DoDataExchange(pDX);
  //{{AFX_DATA_MAP(CESettingsDlg)
  DDX_Control(pDX, IDC_0C_BEEP_ON_ERROR, m_ctrlBeepCheckbox);
  DDX_Control(pDX, IDC_0C_BUTTON_HELP, m_ctrlButtonHelp0C);
  DDX_Control(pDX, IDC_0C_COMBO_LANGUAGE, m_mfcLanguageCtrl);
  DDX_Check(pDX, IDC_0C_CHECK_FOLDERS_SIZE, checkFoldersSize);
  DDX_Check(pDX, IDC_0C_CHECK_RUN_MINIMISED, runMinimized);
  DDX_Check(pDX, IDC_0C_CHECK_SHOW_GRID, listCtrlGrid);
  DDX_Check(pDX, IDC_0C_CHECK_STARTUP, startAtBoot);
  DDX_Check(pDX, IDC_0C_CHECK_SYSTEM_TRAY, systemTrayIcon);
  DDX_Text(pDX, IDC_0C_EDIT_LOG_SIZE, entriesInLog);
  DDV_MinMaxInt(pDX, entriesInLog, 1, 1048900);
  DDX_Check(pDX, IDC_0C_CHECK_ASK_FOR_EXIT, askBeforeExit);
  DDX_Check(pDX, IDC_0C_BEEP_ON_ERROR, beepOnErrors);
  DDX_Check(pDX, IDC_0C_BEEP_ON_SPEAKER, beepOnSpeaker);
  DDX_Check(pDX, IDC_0C_CHECK_LOG_SUCCESS, includeCopiedFilesInLog);
  DDX_Check(pDX, IDC_0C_CHECK_UPDATES, checkForUpdates);
  //}}AFX_DATA_MAP
}

BEGIN_MESSAGE_MAP(CESettingsDlg, CEDialog)
//{{AFX_MSG_MAP(CESettingsDlg)
ON_CBN_SELENDOK(IDC_0C_COMBO_LANGUAGE, SelectLanguage)
ON_BN_CLICKED(IDC_0C_BUTTON_HELP, OnButtonHelp)
//}}AFX_MSG_MAP
END_MESSAGE_MAP()

BOOL CESettingsDlg::OnInitDialog() {
  CEDialog::OnInitDialog();

  Core()->GetLanguage()->OnInitWindow(this, gControls00C);

  std::vector<CString> l_csaLanguages;
  Core()->GetLanguage()->GetNames(&l_csaLanguages);
  CEHelper::ArrayToCombo(&m_mfcLanguageCtrl, &l_csaLanguages);
  m_mfcLanguageCtrl.SelectString(-1, Core()->GetInterfaceSet()->m_csLanguage);

  m_ctrlBeepCheckbox.AddControlToList(IDC_0C_BEEP_ON_SPEAKER);
  m_ctrlBeepCheckbox.SetCheck(beepOnErrors);

  m_ctrlButtonHelp0C.SetIcon(IDI_ICON_HELP_SMALL);

  return TRUE;
}

void CESettingsDlg::OnOK() {
  if (!UpdateData(TRUE))
    return;

  Core()->GetSystemSet()->checkFoldersSize = checkFoldersSize;
  Core()->GetInterfaceSet()->runMinimized = runMinimized;
  Core()->GetInterfaceSet()->listCtrlGrid = listCtrlGrid;
  Core()->GetInterfaceSet()->startAtBoot = startAtBoot;
  Core()->GetInterfaceSet()->systemTrayIcon = systemTrayIcon;
  Core()->GetSystemSet()->entriesInLog = entriesInLog;
  Core()->GetInterfaceSet()->askBeforeExit = askBeforeExit;
  Core()->GetSystemSet()->beepOnErrors = beepOnErrors;
  Core()->GetSystemSet()->beepOnSpeaker = beepOnSpeaker;
  Core()->GetInterfaceSet()->checkForUpdates = checkForUpdates;
  Core()->GetSystemSet()->includeCopiedFilesInLog = includeCopiedFilesInLog;

  CEDialog::OnOK();
}

void CESettingsDlg::SelectLanguage() {
  CString l_csString;
  int cnt = m_mfcLanguageCtrl.GetCurSel();
  m_mfcLanguageCtrl.GetLBText(cnt, l_csString);
  if (l_csString.Compare(Core()->GetInterfaceSet()->m_csLanguage) != 0) {
    if (Core()->GetLanguage()->ActivateLanguage(l_csString)) {
      Core()->GetInterfaceSet()->m_csLanguage = l_csString;
      Core()->GetLanguage()->PrintActiveLanguage();
    } else {
      Core()->GetLanguage()->ActivateLanguage(Core()->GetInterfaceSet()->m_csLanguage);
      Core()->GetLanguage()->Warning(0x13);
    }
  }
}

void CESettingsDlg::OnButtonHelp() {
  ShellExecute(
      GetDesktopWindow()->m_hWnd, _T( "open" ), _T( "HH.EXE" ), _T( "ms-its:backuptime.chm::/html/settings.html" ), NULL, SW_SHOWDEFAULT);
}
