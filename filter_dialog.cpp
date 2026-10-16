// Document modified at : Sunday, January 24, 2010 4:12:19 AM , by user : Pavel Sokolov , from computer : CREA7OR
// CEFilterDlg.cpp : implementation file
#include "stdafx.h"

#include "filter_dialog.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif


DWORD g_controls00_a[] = {LNG_FILTER_FILES_MASK_DOS_NOTATION, IDC_0A_STATIC, LNG_COMMON_OK, IDOK, LNG_COMMON_CANCEL, IDCANCEL, 0};

DWORD g_tool_tips00_a[] = {LNG_TOOLTIP_COMMON_HELP_BUTTON, IDC_0A_BUTTON_HELP, 0};

FilterDialog::FilterDialog(FilterPointer filter, CWnd* parent_window /*=NULL*/) : CEDialog(FilterDialog::IDD, parent_window) {
  //{{AFX_DATA_INIT(CEFilterDlg)
  //}}AFX_DATA_INIT
  filter_ = filter;
  mask_ = filter_->GetAlias();
  tool_tips_ = g_tool_tips00_a;
}

void FilterDialog::DoDataExchange(CDataExchange* data_exchange) {
  CEDialog::DoDataExchange(data_exchange);
  //{{AFX_DATA_MAP(CEFilterDlg)
  DDX_Control(data_exchange, IDC_0A_BUTTON_HELP, button_help0_a_);
  DDX_Text(data_exchange, IDC_0A_EDIT_MASK, mask_);
  DDV_MaxChars(data_exchange, mask_, 64);
  //}}AFX_DATA_MAP
}

BEGIN_MESSAGE_MAP(FilterDialog, CEDialog)
//{{AFX_MSG_MAP(CEFilterDlg)
ON_BN_CLICKED(IDC_0A_BUTTON_HELP, &FilterDialog::OnButtonHelp)
//}}AFX_MSG_MAP
END_MESSAGE_MAP()

void FilterDialog::OnOK() {
  if (!UpdateData(TRUE))
    return;
  if (mask_.IsEmpty()) {
    Core()->GetLanguage()->Warning(LNG_MESSAGE_MASK_CANNOT_BE_EMPTY);
  } else {
    filter_->SetAlias(mask_);
    CEDialog::OnOK();
  }
}

void FilterDialog::OnCancel() {
  CEDialog::OnCancel();
}

BOOL FilterDialog::OnInitDialog() {
  CEDialog::OnInitDialog();
  Core()->GetLanguage()->OnInitWindow(this, g_controls00_a);

  button_help0_a_.SetIcon(IDI_ICON_HELP_SMALL);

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
