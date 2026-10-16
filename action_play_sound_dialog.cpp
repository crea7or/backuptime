// Document modified at : Sunday, January 24, 2010 4:00:07 AM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"

#include "action_play_sound_dialog.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif


DWORD g_controls012[] = {LNG_SOUND_SPECIFY_THE_PATH_TO_THE_SOUND_FILE,
                         IDC_12_STATIC_00,
                         LNG_COMMON_OK,
                         IDOK,
                         LNG_COMMON_CANCEL,
                         IDCANCEL,
                         LNG_COMMON_ALIAS,
                         IDC_12_STATIC_01,
                         LNG_COMMON_DESCRIPTION,
                         IDC_12_STATIC_02,
                         LNG_COMMON_BROWSE,
                         IDC_12_BUTTON_BROWSE,
                         0};

DWORD g_tool_tips012[] = {LNG_TOOLTIP_COMMON_HELP_BUTTON, IDC_12_BUTTON_HELP, 0};

ActionPlaySoundDialog::ActionPlaySoundDialog(ActionPlaySoundPointer action, CWnd* parent_window)
    : ActionDialog(CLEAN_USE, action, ActionPlaySoundDialog::IDD, parent_window) {
  tool_tips_ = g_tool_tips012;
  //{{AFX_DATA_INIT(ActionPlaySoundDialog)
  // NOTE: the ClassWizard will add member initialization here
  //}}AFX_DATA_INIT
  action_ = action;
}

void ActionPlaySoundDialog::DoDataExchange(CDataExchange* data_exchange) {
  ActionDialog::DoDataExchange(data_exchange);
  //{{AFX_DATA_MAP(ActionPlaySoundDialog)
  DDX_Control(data_exchange, IDC_12_BUTTON_HELP, button_help12_);
  //}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(ActionPlaySoundDialog, ActionDialog)
//{{AFX_MSG_MAP(ActionPlaySoundDialog)
ON_BN_CLICKED(IDC_12_BUTTON_BROWSE, &ActionPlaySoundDialog::OnBrowse)
ON_BN_CLICKED(IDC_12_BUTTON_HELP, &ActionPlaySoundDialog::OnButtonHelp)
//}}AFX_MSG_MAP
END_MESSAGE_MAP()

void ActionPlaySoundDialog::OnBrowse() {
  CString exec;
  if (CEFile::PickTheFile(this, &exec, _T( "Sound files ( *.wav )\0*.wav\0" ))) {
    info_ = exec;
    SetDlgItemText(IDC_EDIT_INFO, info_);
  }
}

void ActionPlaySoundDialog::OnOK() {
  if (CheckAndSaveAlias()) {
    ActionDialog::OnOK();
  }
}

BOOL ActionPlaySoundDialog::OnInitDialog() {
  ActionDialog::OnInitDialog();

  Core()->GetLanguage()->OnInitWindow(this, g_controls012);

  button_help12_.SetIcon(IDI_ICON_HELP_SMALL);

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
