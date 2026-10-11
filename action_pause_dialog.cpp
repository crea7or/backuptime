// Document modified at : Sunday, January 24, 2010 4:00:07 AM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"

#include "action_pause_dialog.h"

#include "backup.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

#define THIS_WND 0x17

DWORD gControls017[] = {0x1700,
                        IDC_17_STATIC_00,
                        0x0200,
                        IDOK,
                        0x0201,
                        IDCANCEL,
                        0x0202,
                        IDC_17_STATIC_02,
                        0x0203,
                        IDC_17_STATIC_03,
                        0x1701,
                        IDC_17_STATIC_01,
                        0};

DWORD gToolTips017[] = {0xA000, IDC_17_BUTTON_HELP, 0xB100, IDC_17_EDIT_MILLISEC, 0};

ActionPauseDialog::ActionPauseDialog(LPACTIONPAUSE lp_ceAction, CWnd* pParent /*=NULL*/)
    : ActionDialog(DO_NOT_USE_INFO, lp_ceAction, ActionPauseDialog::IDD, pParent) {
  mp_dwordToolTips = gToolTips017;
  //{{AFX_DATA_INIT(ActionPauseDialog)
  //}}AFX_DATA_INIT
  mp_ceAction = lp_ceAction;
  m_dwordMilliseconds = mp_ceAction->GetPause();
}

void ActionPauseDialog::DoDataExchange(CDataExchange* pDX) {
  ActionDialog::DoDataExchange(pDX);
  //{{AFX_DATA_MAP(ActionPauseDialog)
  DDX_Control(pDX, IDC_17_BUTTON_HELP, m_ctrlButtonHelp17);
  DDX_Text(pDX, IDC_17_EDIT_MILLISEC, m_dwordMilliseconds);
  DDV_MinMaxDWord(pDX, m_dwordMilliseconds, 1, 4294967295);
  //}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(ActionPauseDialog, ActionDialog)
//{{AFX_MSG_MAP(ActionPauseDialog)
ON_BN_CLICKED(IDC_17_BUTTON_HELP, OnButtonHelp)
//}}AFX_MSG_MAP
END_MESSAGE_MAP()

void ActionPauseDialog::OnOK() {
  if (CheckAndSaveAlias()) {
    mp_ceAction->SetPause(m_dwordMilliseconds);
    ActionDialog::OnOK();
  }
}

BOOL ActionPauseDialog::OnInitDialog() {
  ActionDialog::OnInitDialog();

  Core()->GetLanguage()->OnInitWindow(this, gControls017);

  m_ctrlButtonHelp17.SetIcon(IDI_ICON_HELP_SMALL);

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
