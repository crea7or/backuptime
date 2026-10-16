// Document modified at : Sunday, January 24, 2010 4:03:05 AM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"

#include "action_show_message_dialog.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif


DWORD g_controls011[] = {LNG_SHOW_MESSAGE_ENTER_THE_MESSAGE_TEXT,
                         IDC_11_STATIC_00,
                         LNG_COMMON_OK,
                         IDOK,
                         LNG_COMMON_CANCEL,
                         IDCANCEL,
                         LNG_COMMON_ALIAS,
                         IDC_11_STATIC_01,
                         LNG_COMMON_DESCRIPTION,
                         IDC_11_STATIC_02,
                         0};

DWORD g_tool_tips011[] = {LNG_TOOLTIP_COMMON_HELP_BUTTON, IDC_11_BUTTON_HELP, 0};

ActionShowMessageDialog::ActionShowMessageDialog(ActionShowMessagePointer action, CWnd* parent_window /*=NULL*/)
    : ActionDialog(CLEAN_USE, action, ActionShowMessageDialog::IDD, parent_window) {
  tool_tips_ = g_tool_tips011;
  //{{AFX_DATA_INIT( ActionShowMessageDialog )
  //}}AFX_DATA_INIT
  action_ = action;
}

void ActionShowMessageDialog::DoDataExchange(CDataExchange* data_exchange) {
  ActionDialog::DoDataExchange(data_exchange);
  //{{AFX_DATA_MAP( ActionShowMessageDialog )
  DDX_Control(data_exchange, IDC_11_BUTTON_HELP, button_help11_);
  //}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(ActionShowMessageDialog, ActionDialog)
//{{AFX_MSG_MAP( ActionShowMessageDialog )
ON_BN_CLICKED(IDC_11_BUTTON_HELP, &ActionShowMessageDialog::OnButtonHelp)
//}}AFX_MSG_MAP
END_MESSAGE_MAP()

void ActionShowMessageDialog::OnOK() {
  if (CheckAndSaveAlias()) {
    ActionDialog::OnOK();
  }
}

BOOL ActionShowMessageDialog::OnInitDialog() {
  ActionDialog::OnInitDialog();

  Core()->GetLanguage()->OnInitWindow(this, g_controls011);

  button_help11_.SetIcon(IDI_ICON_HELP_SMALL);

  return TRUE;
}

void ActionShowMessageDialog::OnButtonHelp() {
  ShellExecute(GetDesktopWindow()->m_hWnd,
               _T( "open" ),
               _T( "HH.EXE" ),
               _T( "ms-its:backuptime.chm::/html/action-show-message.html" ),
               NULL,
               SW_SHOWDEFAULT);
}
