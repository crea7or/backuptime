// Document modified at : Sunday, January 24, 2010 4:00:07 AM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"

#include "action_play_sound_dialog.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

#define THIS_WND 0x12

DWORD gControls012[] = {0x1200,
                        IDC_12_STATIC_00,
                        0x0200,
                        IDOK,
                        0x0201,
                        IDCANCEL,
                        0x0202,
                        IDC_12_STATIC_01,
                        0x0203,
                        IDC_12_STATIC_02,
                        0x020A,
                        IDC_12_BUTTON_BROWSE,
                        0};

DWORD gToolTips012[] = {0xA000, IDC_12_BUTTON_HELP, 0};

ActionPlaySoundDialog::ActionPlaySoundDialog(LPACTIONPLAYSOUND lp_ceAction, CWnd* pParent)
    : ActionDialog(CLEAN_USE, lp_ceAction, ActionPlaySoundDialog::IDD, pParent) {
  mp_dwordToolTips = gToolTips012;
  //{{AFX_DATA_INIT(ActionPlaySoundDialog)
  // NOTE: the ClassWizard will add member initialization here
  //}}AFX_DATA_INIT
  mp_ceAction = lp_ceAction;
}

void ActionPlaySoundDialog::DoDataExchange(CDataExchange* pDX) {
  ActionDialog::DoDataExchange(pDX);
  //{{AFX_DATA_MAP(ActionPlaySoundDialog)
  DDX_Control(pDX, IDC_12_BUTTON_HELP, m_ctrlButtonHelp12);
  //}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(ActionPlaySoundDialog, ActionDialog)
//{{AFX_MSG_MAP(ActionPlaySoundDialog)
ON_BN_CLICKED(IDC_12_BUTTON_BROWSE, OnBrowse)
ON_BN_CLICKED(IDC_12_BUTTON_HELP, OnButtonHelp)
//}}AFX_MSG_MAP
END_MESSAGE_MAP()

void ActionPlaySoundDialog::OnBrowse() {
  CString l_csExec;
  if (CEFile::PickTheFile(this, &l_csExec, _T( "Sound files ( *.wav )\0*.wav\0" ))) {
    m_csInfo = l_csExec;
    SetDlgItemText(IDC_EDIT_INFO, m_csInfo);
  }
}

void ActionPlaySoundDialog::OnOK() {
  if (CheckAndSaveAlias()) {
    ActionDialog::OnOK();
  }
}

BOOL ActionPlaySoundDialog::OnInitDialog() {
  ActionDialog::OnInitDialog();

  Core()->GetLanguage()->OnInitWindow(this, gControls012);

  m_ctrlButtonHelp12.SetIcon(IDI_ICON_HELP_SMALL);

  return TRUE;
}

void ActionPlaySoundDialog::OnButtonHelp() {
  ShellExecute(GetDesktopWindow()->m_hWnd,
               _T( "open" ),
               _T( "HH.EXE" ),
               _T( "ms-its:backuptime.chm::/html/action-play-sound.html" ),
               NULL,
               SW_SHOWDEFAULT);
}
