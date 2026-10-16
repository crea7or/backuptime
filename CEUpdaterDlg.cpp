// Document modified at : Sunday, March 21, 2010 4:24:17 AM , by user : Pavel Sokolov , from computer : CREA7OR
// CEUpdaterDlg.cpp : implementation file
//

#include "stdafx.h"

#include "CEUpdaterDlg.h"

#include "CERichEditMemoryStorage.h"
#include "resource.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif


DWORD g_controls03_f[] = {LNG_UPDATE_MESSAGE_FROM_CEZEO_SOFTWARE,
                          IDC_3F_STATIC_00,
                          LNG_UPDATE_SAVE_TO,
                          IDC_3F_STATIC_01,
                          LNG_UPDATE_CHECK_FOR_UPDATES,
                          IDC_3F_CHECK_FOR_UPDATES,
                          LNG_UPDATE_DOWNLOAD,
                          IDOK,
                          LNG_COMMON_OK,
                          IDCANCEL,
                          0};

DWORD g_tool_tips03_f[] = {
    //	LNG_TOOLTIP_COMMON_HELP_BUTTON, IDC_04_BUTTON_HELP,
    0};

CEUpdaterDlg::CEUpdaterDlg(CWnd* parent_window /*=NULL*/) : CDialog(CEUpdaterDlg::IDD, parent_window) {
  message_ = nullptr;
  message_size_ = 0;
  //{{AFX_DATA_INIT(CEUpdaterDlg)
  //}}AFX_DATA_INIT
  path_ = Core()->GetSystemSet()->update_save_path_;
  if (path_.IsEmpty()) {
    if (Core()->GetRunTimeSet()->my_documents_path_.IsEmpty()) {
      path_ = _T( "C:\\" );
    } else {
      path_ = Core()->GetRunTimeSet()->my_documents_path_;
    }
  }
  check_for_updates_ = Core()->GetInterfaceSet()->check_for_updates_;
}

void CEUpdaterDlg::DoDataExchange(CDataExchange* data_exchange) {
  CDialog::DoDataExchange(data_exchange);
  //{{AFX_DATA_MAP(CEUpdaterDlg)
  DDX_Control(data_exchange, IDC_3F_BUTTON_HELP, help_button_);
  DDX_Control(data_exchange, IDC_3F_BUTTON_BROWSE, button_browse_);
  DDX_Text(data_exchange, IDC_3F_PATH, path_);
  DDV_MaxChars(data_exchange, path_, 250);
  DDX_Control(data_exchange, IDC_3F_MESSAGE, rich_edit_message_);
  DDX_Check(data_exchange, IDC_3F_CHECK_FOR_UPDATES, check_for_updates_);
  //}}AFX_DATA_MAP
}

BEGIN_MESSAGE_MAP(CEUpdaterDlg, CDialog)
//{{AFX_MSG_MAP(CEUpdaterDlg)
ON_BN_CLICKED(IDC_3F_BUTTON_HELP, &CEUpdaterDlg::OnButtonHelp)
ON_BN_CLICKED(IDC_3F_BUTTON_BROWSE, &CEUpdaterDlg::OnButtonBrowse)
//}}AFX_MSG_MAP
END_MESSAGE_MAP()

BOOL CEUpdaterDlg::OnInitDialog() {
  CDialog::OnInitDialog();

  Core()->GetLanguage()->OnInitWindow(this, g_controls03_f);

  CFont* font = GetFont();
  font->GetLogFont(&Core()->GetInterfaceSet()->font_style_text_);

  rich_edit_message_.InitRichEdit();

  CERichEditMemoryStorage rich_edit_buffer(message_, message_size_, CERichEditMemoryStorage::enModeStreamIn);
  rich_edit_message_.StreamIn(SF_RTF, rich_edit_buffer);

  SetForegroundWindow();

  return TRUE;
}

void CEUpdaterDlg::OnCancel() {
  if (UpdateData()) {
    Core()->GetSystemSet()->update_save_path_ = path_;
    Core()->GetInterfaceSet()->check_for_updates_ = check_for_updates_;
  }
  CDialog::OnCancel();
}

void CEUpdaterDlg::OnButtonHelp() {
}

void CEUpdaterDlg::OnButtonBrowse() {
  UpdateData();
  CString folder;
  if (CEFile::PickTheFolder(this, &folder)) {
    path_ = folder;
    GetDlgItem(IDC_3F_PATH)->SetWindowText(folder);
  }
}

void CEUpdaterDlg::OnOK() {
  if (!UpdateData())
    return;
  ExplainDownload();
  Core()->GetSystemSet()->update_save_path_ = path_;
  Core()->GetInterfaceSet()->check_for_updates_ = check_for_updates_;

  CDialog::OnOK();
}

void CEUpdaterDlg::ExplainDownload() {
  Core()->GetLanguage()->Warning(LNG_MESSAGE_UPDATE_WILL_BE_DOWNLOADED_IN_THE_BACKGROUD_YOU_MAY, MB_ICONINFORMATION);
}
