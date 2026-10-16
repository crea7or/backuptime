// Document modified at : Tuesday, May 11, 2010 11:59:58 PM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"

#include "action_power_dialog.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif


DWORD g_controls019[] = {LNG_POWER_OPERATION,
                         IDC_19_STATIC_00,
                         LNG_COMMON_OK,
                         IDOK,
                         LNG_COMMON_CANCEL,
                         IDCANCEL,
                         LNG_COMMON_ALIAS,
                         IDC_19_STATIC_01,
                         LNG_COMMON_DESCRIPTION,
                         IDC_19_STATIC_02,
                         LNG_POWER_FORCE_OPERATION,
                         IDC_19_CHECK_FORCE,
                         LNG_POWER_HIBERNATE_MODE,
                         IDC_19_CHECK_HIBERNATE,
                         0};

DWORD g_tool_tips019[] = {LNG_TOOLTIP_COMMON_HELP_BUTTON, IDC_19_BUTTON_HELP, 0};

ActionPowerDialog::ActionPowerDialog(ActionPowerPointer action, CWnd* parent_window /*=NULL*/)
    : ActionDialog(DO_NOT_USE_INFO, action, ActionPowerDialog::IDD, parent_window) {
  tool_tips_ = g_tool_tips019;
  //{{AFX_DATA_INIT(ActionPowerDialog)
  // NOTE: the ClassWizard will add member initialization here
  //}}AFX_DATA_INIT
  action_ = action;
}

void ActionPowerDialog::DoDataExchange(CDataExchange* data_exchange) {
  ActionDialog::DoDataExchange(data_exchange);
  //{{AFX_DATA_MAP(ActionPowerDialog)
  DDX_Control(data_exchange, IDC_19_BUTTON_HELP, button_help19_);
  DDX_Control(data_exchange, IDC_19_CHECK_HIBERNATE, button_hibernate_);
  DDX_Control(data_exchange, IDC_19_CHECK_FORCE, button_force_);
  DDX_Control(data_exchange, IDC_19_COMBO, combo_ctrl_);
  //}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(ActionPowerDialog, ActionDialog)
//{{AFX_MSG_MAP(ActionPowerDialog)
ON_BN_CLICKED(IDC_19_BUTTON_HELP, &ActionPowerDialog::OnButtonHelp)
//}}AFX_MSG_MAP
END_MESSAGE_MAP()

BOOL ActionPowerDialog::OnInitDialog() {
  ActionDialog::OnInitDialog();

  Core()->GetLanguage()->OnInitWindow(this, g_controls019);

  std::vector<CString> array;
  Core()->GetLanguage()->GetArray(LNG_GROUP_POWER_OPERATIONS, &array);
  CEHelper::ArrayToCombo(&combo_ctrl_, &array);

  button_help19_.SetIcon(IDI_ICON_HELP_SMALL);

  if (HibernationAvailable()) {
    button_hibernate_.SetInvert(TRUE);
    button_hibernate_.AddControlToList(IDC_19_COMBO);
    button_hibernate_.AddControlToList(IDC_19_STATIC_00);
    button_hibernate_.SetCheck(action_->IsHibernate());
  } else {
    button_hibernate_.EnableWindow(FALSE);
  }

  button_force_.SetCheck(action_->IsForce());
  combo_ctrl_.SetCurSel(action_->GetOperation());

  return TRUE;
}

BOOL ActionPowerDialog::HibernationAvailable() const {
  CEGetFromDll library(L"POWRPROF.DLL");
  using Query = BOOL(WINAPI*)();
  const auto query = reinterpret_cast<Query>(library.GetProcAddress("IsPwrHibernateAllowed"));
  return query && query();
}

void ActionPowerDialog::OnButtonHelp() {
  ShellExecute(GetDesktopWindow()->m_hWnd,
               _T( "open" ),
               _T( "HH.EXE" ),
               _T( "ms-its:backuptime.chm::/html/action-power.html" ),
               NULL,
               SW_SHOWDEFAULT);
}

void ActionPowerDialog::OnOK() {
  if (CheckAndSaveAlias()) {
    action_->SetHibernate(button_hibernate_.GetCheck());
    action_->SetForce(button_force_.GetCheck());
    action_->SetOperation(combo_ctrl_.GetCurSel());
    ActionDialog::OnOK();
  }
}
