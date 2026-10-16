// Document modified at : Sunday, January 24, 2010 4:00:07 AM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"

#include "action_execute_dialog.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif


DWORD g_controls014[] = {LNG_EXECUTE_SELECT_THE_PATH_TO_THE_EXECUTABLE_FILE,
                         IDC_14_STATIC_00,
                         LNG_COMMON_OK,
                         IDOK,
                         LNG_COMMON_CANCEL,
                         IDCANCEL,
                         LNG_COMMON_BROWSE,
                         IDC_14_BUTTON_BROWSE,
                         LNG_EXECUTE_ENTER_THE_ARGUMENTS_FOR_THE_EXECUTABLE_FILE,
                         IDC_14_STATIC_01,
                         0};

DWORD g_tool_tips014[] = {LNG_TOOLTIP_COMMON_HELP_BUTTON, IDC_14_BUTTON_HELP, 0};

ActionExecuteDialog::ActionExecuteDialog(ActionExecutePointer action, CWnd* parent_window /*=NULL*/)
    : ActionDialog(CLEAN_USE, action, ActionExecuteDialog::IDD, parent_window) {
  tool_tips_ = g_tool_tips014;
  //{{AFX_DATA_INIT(ActionExecuteDialog)
  //}}AFX_DATA_INIT
  action_ = action;
  arguments_ = action_->GetArguments();
}

void ActionExecuteDialog::DoDataExchange(CDataExchange* data_exchange) {
  ActionDialog::DoDataExchange(data_exchange);
  //{{AFX_DATA_MAP(ActionExecuteDialog)
  DDX_Control(data_exchange, IDC_14_BUTTON_HELP, button_help14_);
  DDX_Text(data_exchange, IDC_14_EDIT_ARGUMENTS, arguments_);
  DDV_MaxChars(data_exchange, arguments_, 256);
  //}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(ActionExecuteDialog, ActionDialog)
//{{AFX_MSG_MAP(ActionExecuteDialog)
ON_BN_CLICKED(IDC_14_BUTTON_BROWSE, &ActionExecuteDialog::Browse)
ON_BN_CLICKED(IDC_14_BUTTON_HELP, &ActionExecuteDialog::OnButtonHelp)
//}}AFX_MSG_MAP
END_MESSAGE_MAP()

void ActionExecuteDialog::OnOK() {
  if (CheckAndSaveAlias()) {
    action_->SetArguments(arguments_);
    ActionDialog::OnOK();
  }
}

void ActionExecuteDialog::Browse() {
  CString exec;
  if (CEFile::PickTheFile(this, &exec, _T( "All files\0*.*\0" ))) {
    info_ = exec;
    SetDlgItemText(IDC_EDIT_INFO, info_);
  }
}

BOOL ActionExecuteDialog::OnInitDialog() {
  ActionDialog::OnInitDialog();

  Core()->GetLanguage()->OnInitWindow(this, g_controls014);

  button_help14_.SetIcon(IDI_ICON_HELP_SMALL);

  return TRUE;
}

void ActionExecuteDialog::OnButtonHelp() {
  ShellExecute(GetDesktopWindow()->m_hWnd,
               _T( "open" ),
               _T( "HH.EXE" ),
               _T( "ms-its:backuptime.chm::/html/action-execute.html" ),
               NULL,
               SW_SHOWDEFAULT);
}
