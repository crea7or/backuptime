// Document modified at : Sunday, January 24, 2010 4:03:05 AM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"

#include "action_show_message_dialog.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

#define THIS_WND 0x11

DWORD gControls011[] = {0x1100, IDC_11_STATIC_00, 0x0200, IDOK, 0x0201, IDCANCEL, 0x0202, IDC_11_STATIC_01, 0x0203, IDC_11_STATIC_02, 0};

DWORD gToolTips011[] = {0xA000, IDC_11_BUTTON_HELP, 0};

ActionShowMessageDialog::ActionShowMessageDialog(LPACTIONSHOWMESSAGE lp_ceAction, CWnd* pParent /*=NULL*/)
    : ActionDialog(CLEAN_USE, lp_ceAction, ActionShowMessageDialog::IDD, pParent) {
  mp_dwordToolTips = gToolTips011;
  //{{AFX_DATA_INIT( ActionShowMessageDialog )
  //}}AFX_DATA_INIT
  mp_ceAction = lp_ceAction;
}

void ActionShowMessageDialog::DoDataExchange(CDataExchange* pDX) {
  ActionDialog::DoDataExchange(pDX);
  //{{AFX_DATA_MAP( ActionShowMessageDialog )
  DDX_Control(pDX, IDC_11_BUTTON_HELP, m_ctrlButtonHelp11);
  //}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(ActionShowMessageDialog, ActionDialog)
//{{AFX_MSG_MAP( ActionShowMessageDialog )
ON_BN_CLICKED(IDC_11_BUTTON_HELP, OnButtonHelp)
//}}AFX_MSG_MAP
END_MESSAGE_MAP()

void ActionShowMessageDialog::OnOK() {
  if (CheckAndSaveAlias()) {
    ActionDialog::OnOK();
  }
}

BOOL ActionShowMessageDialog::OnInitDialog() {
  ActionDialog::OnInitDialog();

  Core()->GetLanguage()->OnInitWindow(this, gControls011);

  m_ctrlButtonHelp11.SetIcon(IDI_ICON_HELP_SMALL);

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
