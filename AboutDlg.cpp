// Document modified at : Thursday, April 20, 2017 3:49:23 AM , by user : Pavel , from computer : CREA7OR
// Document modified at : Sunday, May 16, 2010 2:42:26 AM , by user : Pavel Sokolov , from computer : CREA7OR
// AboutDlg.cpp : implementation file
#include "stdafx.h"

#include "AboutDlg.h"

#include "AutoBuildCount.h"
#include "Resource.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif


DWORD g_controls004[] = {LNG_ABOUT_BACKUPTIME_BACKUP_SCHEDULER_AND_REMINDER,
                         IDC_04_STATIC_00,
                         LNG_COMMON_OK,
                         IDOK,
                         LNG_ABOUT_CORPORATE_WEBSITE,
                         IDC_04_STATIC_01,
                         LNG_ABOUT_PRODUCT_WEBSITE,
                         IDC_04_STATIC_02,
                         LNG_ABOUT_TECHNICAL_SUPPORT,
                         IDC_04_STATIC_03,
                         LNG_ABOUT_PURCHASE_BACKUPTIME_ONLINE,
                         IDC_04_STATIC_PURCHASE,
                         LNG_ABOUT_WARNING_THIS_PRODUCT_IS_PROTECTED_BY_COPYRIGHT_LAW_AND,
                         IDC_04_STATIC_05,
                         0};

DWORD g_tool_tips004[] = {LNG_TOOLTIP_COMMON_HELP_BUTTON,
                          IDC_04_BUTTON_HELP,
                          LNG_TOOLTIP_COMMON_VISIT_THE_WEBSITE,
                          IDC_04_STATIC_WEB,
                          LNG_TOOLTIP_COMMON_VISIT_THE_WEBSITE,
                          IDC_04_STATIC_INFO,
                          LNG_TOOLTIP_COMMON_CLICK_FOR_TECHNICAL_SUPPORT,
                          IDC_04_STATIC_EMAIL,
                          LNG_TOOLTIP_COMMON_REGISTRATION_INFO,
                          IDC_04_STATIC_REGINFO,
                          0};

CAboutDlg::CAboutDlg() : CEDialog(CAboutDlg::IDD) {
  //{{AFX_DATA_INIT(CAboutDlg)
  //}}AFX_DATA_INIT
  tool_tips_ = g_tool_tips004;
}

void CAboutDlg::DoDataExchange(CDataExchange* data_exchange) {
  CEDialog::DoDataExchange(data_exchange);
  //{{AFX_DATA_MAP(CAboutDlg)
  DDX_Control(data_exchange, IDC_04_BUTTON_HELP, help_button_);
  //}}AFX_DATA_MAP
  DDX_Control(data_exchange, IDC_04_STATIC_WEB, web_page_);
  DDX_Control(data_exchange, IDC_04_STATIC_EMAIL, support_email_);
  DDX_Control(data_exchange, IDC_04_STATIC_PURCHASE, purchase_page_);
  DDX_Control(data_exchange, IDC_04_STATIC_INFO, info_page_);
}

BEGIN_MESSAGE_MAP(CAboutDlg, CEDialog)
//{{AFX_MSG_MAP(CAboutDlg)
ON_BN_CLICKED(IDC_04_BUTTON_HELP, &CAboutDlg::OnButtonHelp)
//}}AFX_MSG_MAP
END_MESSAGE_MAP()

BOOL CAboutDlg::OnInitDialog() {
  CEDialog::OnInitDialog();

  Core()->GetLanguage()->OnInitWindow(this, g_controls004);

  SetDlgItemText(IDC_04_STATIC_WEB, BACKUPTIME_CORP_PAGE);
  SetDlgItemText(IDC_04_STATIC_INFO, BACKUPTIME_INFO_PAGE);
  SetDlgItemText(IDC_04_STATIC_EMAIL, BACKUPTIME_SUPPORT);

  web_page_.SetURL(BACKUPTIME_CORP_PAGE);
  web_page_.SetLinkCursor(LoadCursor(AfxGetInstanceHandle(), MAKEINTRESOURCE(IDC_CURSOR_HAND)));

  purchase_page_.SetURL(BACKUPTIME_REG_PAGE);
  purchase_page_.SetLinkCursor(LoadCursor(AfxGetInstanceHandle(), MAKEINTRESOURCE(IDC_CURSOR_HAND)));

  info_page_.SetURL(BACKUPTIME_INFO_PAGE);
  info_page_.SetLinkCursor(LoadCursor(AfxGetInstanceHandle(), MAKEINTRESOURCE(IDC_CURSOR_HAND)));

  CString subject;
  subject.Format(BACKUPTIME_SUPPORT, BACKUPTIME);
  support_email_.SetURL(subject);
  support_email_.SetLinkCursor(LoadCursor(AfxGetInstanceHandle(), MAKEINTRESOURCE(IDC_CURSOR_HAND)));

  CString temporary_text, text;
  Core()->GetLanguage()->GetString(LNG_MESSAGE_BUILD, &temporary_text);
  text.Format(temporary_text, BUILDCOUNT_NUM);
  SetDlgItemText(IDC_04_STATIC_BUILD, text);
  SetDlgItemText(IDC_04_STATIC_VERSION, BACKUPTIME);

  help_button_.SetIcon(IDI_ICON_HELP_SMALL);

  return TRUE;
}

void CAboutDlg::OnButtonHelp() {
  ShellExecute(
      GetDesktopWindow()->m_hWnd, _T( "open" ), _T( "HH.EXE" ), _T( "ms-its:backuptime.chm::/html/about.html" ), NULL, SW_SHOWDEFAULT);
}
