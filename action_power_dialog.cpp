// Document modified at : Tuesday, May 11, 2010 11:59:58 PM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"

#include "action_power_dialog.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

#define THIS_WND 0x19

DWORD gControls019[] = {0x1900,
                        IDC_19_STATIC_00,
                        0x0200,
                        IDOK,
                        0x0201,
                        IDCANCEL,
                        0x0202,
                        IDC_19_STATIC_01,
                        0x0203,
                        IDC_19_STATIC_02,
                        0x1901,
                        IDC_19_CHECK_FORCE,
                        0x1902,
                        IDC_19_CHECK_HIBERNATE,
                        0};

DWORD gToolTips019[] = {0xA000, IDC_19_BUTTON_HELP, 0};

ActionPowerDialog::ActionPowerDialog(LPACTIONPOWER lp_ceAction, CWnd* pParent /*=NULL*/)
    : ActionDialog(DO_NOT_USE_INFO, lp_ceAction, ActionPowerDialog::IDD, pParent) {
  mp_dwordToolTips = gToolTips019;
  //{{AFX_DATA_INIT(ActionPowerDialog)
  // NOTE: the ClassWizard will add member initialization here
  //}}AFX_DATA_INIT
  mp_ceAction = lp_ceAction;
}

void ActionPowerDialog::DoDataExchange(CDataExchange* pDX) {
  ActionDialog::DoDataExchange(pDX);
  //{{AFX_DATA_MAP(ActionPowerDialog)
  DDX_Control(pDX, IDC_19_BUTTON_HELP, m_ctrlButtonHelp19);
  DDX_Control(pDX, IDC_19_CHECK_HIBERNATE, m_ctrlButtonHibernate);
  DDX_Control(pDX, IDC_19_CHECK_FORCE, m_ctrlButtonForce);
  DDX_Control(pDX, IDC_19_COMBO, m_mfcComboCtrl);
  //}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(ActionPowerDialog, ActionDialog)
//{{AFX_MSG_MAP(ActionPowerDialog)
ON_BN_CLICKED(IDC_19_BUTTON_HELP, OnButtonHelp)
//}}AFX_MSG_MAP
END_MESSAGE_MAP()

BOOL ActionPowerDialog::OnInitDialog() {
  ActionDialog::OnInitDialog();

  Core()->GetLanguage()->OnInitWindow(this, gControls019);

  std::vector<CString> l_csaArray;
  Core()->GetLanguage()->GetArray(0x88, &l_csaArray);
  CEHelper::ArrayToCombo(&m_mfcComboCtrl, &l_csaArray);

  m_ctrlButtonHelp19.SetIcon(IDI_ICON_HELP_SMALL);

  CEGetFromDll l_ceDll(_T( "POWRPROF.DLL" ));
  BOOL(PASCAL * lp_fnIsPwrHibernateAllowed)(VOID);
  (FARPROC&)lp_fnIsPwrHibernateAllowed = l_ceDll.GetProcAddress(LPSTR("IsPwrHibernateAllowed"));
  if ((lp_fnIsPwrHibernateAllowed != NULL) && (lp_fnIsPwrHibernateAllowed() == TRUE)) {
    m_ctrlButtonHibernate.SetInvert(TRUE);
    m_ctrlButtonHibernate.AddControlToList(IDC_19_COMBO);
    m_ctrlButtonHibernate.AddControlToList(IDC_19_STATIC_00);
    m_ctrlButtonHibernate.SetCheck(mp_ceAction->IsHibernate());
    mp_ceAction->SetHibernate(FALSE);
  } else {
    m_ctrlButtonHibernate.EnableWindow(FALSE);
  }

  m_ctrlButtonForce.SetCheck(mp_ceAction->IsForce());
  m_mfcComboCtrl.SetCurSel(mp_ceAction->GetOperation());

  return TRUE;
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
    mp_ceAction->SetHibernate(m_ctrlButtonHibernate.GetCheck());
    mp_ceAction->SetForce(m_ctrlButtonForce.GetCheck());
    mp_ceAction->SetOperation(m_mfcComboCtrl.GetCurSel());
    ActionDialog::OnOK();
  }
}
