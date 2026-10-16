// Document modified at : Sunday, January 24, 2010 4:00:07 AM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"

#include "action_pause_dialog.h"

#include "backup.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif


DWORD g_controls017[] = {LNG_PAUSE_PAUSE_FOR,
                         IDC_17_STATIC_00,
                         LNG_COMMON_OK,
                         IDOK,
                         LNG_COMMON_CANCEL,
                         IDCANCEL,
                         LNG_COMMON_ALIAS,
                         IDC_17_STATIC_02,
                         LNG_COMMON_DESCRIPTION,
                         IDC_17_STATIC_03,
                         LNG_PAUSE_MILLISECONDS,
                         IDC_17_STATIC_01,
                         0};

DWORD g_tool_tips017[] = {
    LNG_TOOLTIP_COMMON_HELP_BUTTON, IDC_17_BUTTON_HELP, LNG_TOOLTIP_PAUSE_SET_HERE_A_WAITING_TIME_IN_MILLISECONDS, IDC_17_EDIT_MILLISEC, 0};

ActionPauseDialog::ActionPauseDialog(ActionPausePointer action, CWnd* parent_window /*=NULL*/)
    : ActionDialog(DO_NOT_USE_INFO, action, ActionPauseDialog::IDD, parent_window) {
  tool_tips_ = g_tool_tips017;
  //{{AFX_DATA_INIT(ActionPauseDialog)
  //}}AFX_DATA_INIT
  action_ = action;
  milliseconds_ = action_->GetPause();
}

void ActionPauseDialog::DoDataExchange(CDataExchange* data_exchange) {
  ActionDialog::DoDataExchange(data_exchange);
  //{{AFX_DATA_MAP(ActionPauseDialog)
  DDX_Control(data_exchange, IDC_17_BUTTON_HELP, button_help17_);
  DDX_Text(data_exchange, IDC_17_EDIT_MILLISEC, milliseconds_);
  DDV_MinMaxDWord(data_exchange, milliseconds_, 1, 4294967295);
  //}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(ActionPauseDialog, ActionDialog)
//{{AFX_MSG_MAP(ActionPauseDialog)
ON_BN_CLICKED(IDC_17_BUTTON_HELP, &ActionPauseDialog::OnButtonHelp)
//}}AFX_MSG_MAP
END_MESSAGE_MAP()

void ActionPauseDialog::OnOK() {
  if (CheckAndSaveAlias()) {
    action_->SetPause(milliseconds_);
    ActionDialog::OnOK();
  }
}

BOOL ActionPauseDialog::OnInitDialog() {
  ActionDialog::OnInitDialog();

  Core()->GetLanguage()->OnInitWindow(this, g_controls017);

  button_help17_.SetIcon(IDI_ICON_HELP_SMALL);

  return TRUE;  // return TRUE unless you set the focus to a control
                // EXCEPTION: OCX Property Pages should return FALSE
}

void ActionPauseDialog::OnButtonHelp() {
  ShellExecute(GetDesktopWindow()->m_hWnd,
               _T( "open" ),
               _T( "HH.EXE" ),
               _T( "ms-its:backuptime.chm::/html/action-pause.html" ),
               NULL,
               SW_SHOWDEFAULT);
}
