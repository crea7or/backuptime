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

#define THIS_WND 0x3F

DWORD gControls03F[] = {
    0x3F00, IDC_3F_STATIC_00, 0x3F01, IDC_3F_STATIC_01, 0x3FFF, IDC_3F_CHECK_FOR_UPDATES, 0x3F02, IDOK, 0x0200, IDCANCEL, 0};

DWORD gToolTips03F[] = {
    //	0xA000, IDC_04_BUTTON_HELP,
    0};

CEUpdaterDlg::CEUpdaterDlg(CWnd* pParent /*=NULL*/) : CDialog(CEUpdaterDlg::IDD, pParent) {
  mp_byteMessage = nullptr;
  m_dwordMessageSize = 0;
  //{{AFX_DATA_INIT(CEUpdaterDlg)
  //}}AFX_DATA_INIT
  m_csPath = Core()->GetSystemSet()->m_csUpdateSavePath;
  if (m_csPath.IsEmpty()) {
    if (Core()->GetRunTimeSet()->m_csMyDocumentsPath.IsEmpty()) {
      m_csPath = _T( "C:\\" );
    } else {
      m_csPath = Core()->GetRunTimeSet()->m_csMyDocumentsPath;
    }
  }
  checkForUpdates = Core()->GetInterfaceSet()->checkForUpdates;
}

void CEUpdaterDlg::DoDataExchange(CDataExchange* pDX) {
  CDialog::DoDataExchange(pDX);
  //{{AFX_DATA_MAP(CEUpdaterDlg)
  DDX_Control(pDX, IDC_3F_BUTTON_HELP, m_ctrlButtonHelp);
  DDX_Control(pDX, IDC_3F_BUTTON_BROWSE, m_ctrlButtonBrowse);
  DDX_Text(pDX, IDC_3F_PATH, m_csPath);
  DDV_MaxChars(pDX, m_csPath, 250);
  DDX_Control(pDX, IDC_3F_MESSAGE, m_ctrlRichEditMessage);
  DDX_Check(pDX, IDC_3F_CHECK_FOR_UPDATES, checkForUpdates);
  //}}AFX_DATA_MAP
}

BEGIN_MESSAGE_MAP(CEUpdaterDlg, CDialog)
//{{AFX_MSG_MAP(CEUpdaterDlg)
ON_BN_CLICKED(IDC_3F_BUTTON_HELP, OnButtonHelp)
ON_BN_CLICKED(IDC_3F_BUTTON_BROWSE, OnButtonBrowse)
//}}AFX_MSG_MAP
END_MESSAGE_MAP()

BOOL CEUpdaterDlg::OnInitDialog() {
  CDialog::OnInitDialog();

  Core()->GetLanguage()->OnInitWindow(this, gControls03F);

  CFont* lp_mfcFont = GetFont();
  lp_mfcFont->GetLogFont(&Core()->GetInterfaceSet()->m_stFontStyleText);

  m_ctrlRichEditMessage.InitRichEdit();

  CERichEditMemoryStorage l_ceRichEditBuffer(mp_byteMessage, m_dwordMessageSize, CERichEditMemoryStorage::enModeStreamIn);
  m_ctrlRichEditMessage.StreamIn(SF_RTF, l_ceRichEditBuffer);

  SetForegroundWindow();

  return TRUE;
}

void CEUpdaterDlg::OnCancel() {
  if (UpdateData()) {
    Core()->GetSystemSet()->m_csUpdateSavePath = m_csPath;
    Core()->GetInterfaceSet()->checkForUpdates = checkForUpdates;
  }
  CDialog::OnCancel();
}

void CEUpdaterDlg::OnButtonHelp() {
}

void CEUpdaterDlg::OnButtonBrowse() {
  UpdateData();
  CString l_csFolder;
  if (CEFile::PickTheFolder(this, &l_csFolder)) {
    m_csPath = l_csFolder;
    GetDlgItem(IDC_3F_PATH)->SetWindowText(l_csFolder);
  }
}

void CEUpdaterDlg::OnOK() {
  if (!UpdateData())
    return;
  ExplainDownload();
  Core()->GetSystemSet()->m_csUpdateSavePath = m_csPath;
  Core()->GetInterfaceSet()->checkForUpdates = checkForUpdates;

  CDialog::OnOK();
}

void CEUpdaterDlg::ExplainDownload() {
  Core()->GetLanguage()->Warning(0x29, MB_ICONINFORMATION);
}
