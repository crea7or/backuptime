// Document modified at : Sunday, January 24, 2010 4:12:19 AM , by user : Pavel Sokolov , from computer : CREA7OR
// CEFilterDlg.cpp : implementation file
#include "stdafx.h"

#include "filter_dialog.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

#define THIS_WND 0x0A

DWORD gControls00A[] = {0x0A00, IDC_0A_STATIC, 0x0200, IDOK, 0x0201, IDCANCEL, 0};

DWORD gToolTips00A[] = {0xA000, IDC_0A_BUTTON_HELP, 0};

FilterDialog::FilterDialog(LPFILTER lp_ceFilter, CWnd* pParent /*=NULL*/) : CEDialog(FilterDialog::IDD, pParent) {
  //{{AFX_DATA_INIT(CEFilterDlg)
  //}}AFX_DATA_INIT
  mp_ceFilter = lp_ceFilter;
  m_csMask = mp_ceFilter->GetAlias();
  mp_dwordToolTips = gToolTips00A;
}

void FilterDialog::DoDataExchange(CDataExchange* pDX) {
  CEDialog::DoDataExchange(pDX);
  //{{AFX_DATA_MAP(CEFilterDlg)
  DDX_Control(pDX, IDC_0A_BUTTON_HELP, m_ctrlButtonHelp0A);
  DDX_Text(pDX, IDC_0A_EDIT_MASK, m_csMask);
  DDV_MaxChars(pDX, m_csMask, 64);
  //}}AFX_DATA_MAP
}

BEGIN_MESSAGE_MAP(FilterDialog, CEDialog)
//{{AFX_MSG_MAP(CEFilterDlg)
ON_BN_CLICKED(IDC_0A_BUTTON_HELP, OnButtonHelp)
//}}AFX_MSG_MAP
END_MESSAGE_MAP()

void FilterDialog::OnOK() {
  if (!UpdateData(TRUE))
    return;
  if (m_csMask.IsEmpty()) {
    Core()->GetLanguage()->Warning(0x08);
  } else {
    mp_ceFilter->SetAlias(m_csMask);
    CEDialog::OnOK();
  }
}

void FilterDialog::OnCancel() {
  CEDialog::OnCancel();
}

BOOL FilterDialog::OnInitDialog() {
  CEDialog::OnInitDialog();
  Core()->GetLanguage()->OnInitWindow(this, gControls00A);

  m_ctrlButtonHelp0A.SetIcon(IDI_ICON_HELP_SMALL);

  return TRUE;
}

void FilterDialog::OnButtonHelp() {
  ShellExecute(GetDesktopWindow()->m_hWnd,
               _T( "open" ),
               _T( "HH.EXE" ),
               _T( "ms-its:backuptime.chm::/html/filter-editor.html" ),
               NULL,
               SW_SHOWDEFAULT);
}
