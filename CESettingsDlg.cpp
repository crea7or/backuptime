// Document modified at : Monday, May 03, 2010 5:38:35 AM , by user : Pavel Sokolov , from computer : CREA7OR
// CESettingsDlg.cpp : implementation file
#include "stdafx.h"

#include "CESettingsDlg.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif


DWORD g_controls00_c[] = {LNG_SETTINGS_START_AT_WINDOWS_STARTUP,
                          IDC_0C_CHECK_STARTUP,
                          LNG_COMMON_OK,
                          IDOK,
                          LNG_COMMON_CANCEL,
                          IDCANCEL,
                          LNG_SETTINGS_SHOW_PROGRAM_IN_THE_SYSTEM_TRAY_ONLY,
                          IDC_0C_CHECK_SYSTEM_TRAY,
                          LNG_SETTINGS_START_IN_MINIMIZED_WINDOW,
                          IDC_0C_CHECK_RUN_MINIMISED,
                          LNG_SETTINGS_ASK_FOR_CONFIRMATION_BEFORE_EXIT,
                          IDC_0C_CHECK_ASK_FOR_EXIT,
                          LNG_SETTINGS_SHOW_GRID_IN_THE_LISTS,
                          IDC_0C_CHECK_SHOW_GRID,
                          LNG_SETTINGS_INTERFACE_LANGUAGE,
                          IDC_0C_STATIC_LANGUAGE,
                          LNG_SETTINGS_CHECK_THE_FOLDERS_SIZE,
                          IDC_0C_CHECK_FOLDERS_SIZE,
                          LNG_SETTINGS_NUMBER_OF_MESSAGES_IN_THE_LOG,
                          IDC_0C_STATIC_LOG_SIZE,
                          LNG_SETTINGS_BEEP_ON_ERROR,
                          IDC_0C_BEEP_ON_ERROR,
                          LNG_SETTINGS_BEEP_VIA_PC_SPEAKER,
                          IDC_0C_BEEP_ON_SPEAKER,
                          LNG_SETTINGS_CHECK_FOR_UPDATES_EVERY_WEEK,
                          IDC_0C_CHECK_UPDATES,
                          LNG_SETTINGS_INCLUDE_SUCCESS_FILE_COPY_MESSAGES,
                          IDC_0C_CHECK_LOG_SUCCESS,
                          0};

DWORD g_tool_tips00_c[] = {LNG_TOOLTIP_COMMON_HELP_BUTTON, IDC_0C_BUTTON_HELP, 0};

CESettingsDlg::CESettingsDlg(CWnd* parent_window /*=NULL*/) : CEDialog(CESettingsDlg::IDD, parent_window) {
  tool_tips_ = g_tool_tips00_c;
  //{{AFX_DATA_INIT(CESettingsDlg)
  //}}AFX_DATA_INIT
  check_folders_size_ = Core()->GetSystemSet()->check_folders_size_;
  run_minimized_ = Core()->GetInterfaceSet()->run_minimized_;
  list_grid_ = Core()->GetInterfaceSet()->list_grid_;
  start_at_boot_ = Core()->GetInterfaceSet()->start_at_boot_;
  system_tray_icon_ = Core()->GetInterfaceSet()->system_tray_icon_;
  entries_in_log_ = Core()->GetSystemSet()->entries_in_log_;
  ask_before_exit_ = Core()->GetInterfaceSet()->ask_before_exit_;
  beep_on_errors_ = Core()->GetSystemSet()->beep_on_errors_;
  beep_on_speaker_ = Core()->GetSystemSet()->beep_on_speaker_;
  check_for_updates_ = Core()->GetInterfaceSet()->check_for_updates_;
  include_copied_files_in_log_ = Core()->GetSystemSet()->include_copied_files_in_log_;
}

void CESettingsDlg::DoDataExchange(CDataExchange* data_exchange) {
  CEDialog::DoDataExchange(data_exchange);
  //{{AFX_DATA_MAP(CESettingsDlg)
  DDX_Control(data_exchange, IDC_0C_BEEP_ON_ERROR, beep_checkbox_);
  DDX_Control(data_exchange, IDC_0C_BUTTON_HELP, help_button_);
  DDX_Control(data_exchange, IDC_0C_COMBO_LANGUAGE, language_ctrl_);
  DDX_Check(data_exchange, IDC_0C_CHECK_FOLDERS_SIZE, check_folders_size_);
  DDX_Check(data_exchange, IDC_0C_CHECK_RUN_MINIMISED, run_minimized_);
  DDX_Check(data_exchange, IDC_0C_CHECK_SHOW_GRID, list_grid_);
  DDX_Check(data_exchange, IDC_0C_CHECK_STARTUP, start_at_boot_);
  DDX_Check(data_exchange, IDC_0C_CHECK_SYSTEM_TRAY, system_tray_icon_);
  DDX_Text(data_exchange, IDC_0C_EDIT_LOG_SIZE, entries_in_log_);
  DDV_MinMaxInt(data_exchange, entries_in_log_, 1, 1048900);
  DDX_Check(data_exchange, IDC_0C_CHECK_ASK_FOR_EXIT, ask_before_exit_);
  DDX_Check(data_exchange, IDC_0C_BEEP_ON_ERROR, beep_on_errors_);
  DDX_Check(data_exchange, IDC_0C_BEEP_ON_SPEAKER, beep_on_speaker_);
  DDX_Check(data_exchange, IDC_0C_CHECK_LOG_SUCCESS, include_copied_files_in_log_);
  DDX_Check(data_exchange, IDC_0C_CHECK_UPDATES, check_for_updates_);
  //}}AFX_DATA_MAP
}

BEGIN_MESSAGE_MAP(CESettingsDlg, CEDialog)
//{{AFX_MSG_MAP(CESettingsDlg)
ON_CBN_SELENDOK(IDC_0C_COMBO_LANGUAGE, &CESettingsDlg::SelectLanguage)
ON_BN_CLICKED(IDC_0C_BUTTON_HELP, &CESettingsDlg::OnButtonHelp)
//}}AFX_MSG_MAP
END_MESSAGE_MAP()

BOOL CESettingsDlg::OnInitDialog() {
  CEDialog::OnInitDialog();

  Core()->GetLanguage()->OnInitWindow(this, g_controls00_c);

  std::vector<CString> languages;
  Core()->GetLanguage()->GetNames(&languages);
  CEHelper::ArrayToCombo(&language_ctrl_, &languages);
  language_ctrl_.SelectString(-1, Core()->GetInterfaceSet()->language_);

  beep_checkbox_.AddControlToList(IDC_0C_BEEP_ON_SPEAKER);
  beep_checkbox_.SetCheck(beep_on_errors_);

  help_button_.SetIcon(IDI_ICON_HELP_SMALL);

  return TRUE;
}

void CESettingsDlg::OnOK() {
  if (!UpdateData(TRUE))
    return;

  Core()->GetSystemSet()->check_folders_size_ = check_folders_size_;
  Core()->GetInterfaceSet()->run_minimized_ = run_minimized_;
  Core()->GetInterfaceSet()->list_grid_ = list_grid_;
  Core()->GetInterfaceSet()->start_at_boot_ = start_at_boot_;
  Core()->GetInterfaceSet()->system_tray_icon_ = system_tray_icon_;
  Core()->GetSystemSet()->entries_in_log_ = entries_in_log_;
  Core()->GetInterfaceSet()->ask_before_exit_ = ask_before_exit_;
  Core()->GetSystemSet()->beep_on_errors_ = beep_on_errors_;
  Core()->GetSystemSet()->beep_on_speaker_ = beep_on_speaker_;
  Core()->GetInterfaceSet()->check_for_updates_ = check_for_updates_;
  Core()->GetSystemSet()->include_copied_files_in_log_ = include_copied_files_in_log_;

  CEDialog::OnOK();
}

void CESettingsDlg::SelectLanguage() {
  CString text;
  int cnt = language_ctrl_.GetCurSel();
  language_ctrl_.GetLBText(cnt, text);
  if (text.Compare(Core()->GetInterfaceSet()->language_) != 0) {
    if (Core()->GetLanguage()->ActivateLanguage(text)) {
      Core()->GetInterfaceSet()->language_ = text;
      Core()->GetLanguage()->PrintActiveLanguage();
    } else {
      Core()->GetLanguage()->ActivateLanguage(Core()->GetInterfaceSet()->language_);
      Core()->GetLanguage()->Warning(LNG_MESSAGE_CANNOT_LOAD_THE_NEW_LANGUAGE);
    }
  }
}

void CESettingsDlg::OnButtonHelp() {
  ShellExecute(
      GetDesktopWindow()->m_hWnd, _T( "open" ), _T( "HH.EXE" ), _T( "ms-its:backuptime.chm::/html/settings.html" ), NULL, SW_SHOWDEFAULT);
}
