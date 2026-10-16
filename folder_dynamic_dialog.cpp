// Document modified at : Sunday, January 24, 2010 4:12:20 AM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"

#include "folder_dynamic_dialog.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

#define THIS_WND 0x0D

DWORD gControls00D[] = {0x0D00,
                        IDC_0D_STATIC_00,
                        0x0200,
                        IDOK,
                        0x0201,
                        IDCANCEL,
                        0x020A,
                        IDC_0D_BUTTON_BROWSE,
                        0x0D01,
                        IDC_0D_STATIC_01,
                        0x0D02,
                        IDC_0D_STATIC_02,
                        0};

DWORD gToolTips00D[] = {0xA000, IDC_0D_BUTTON_HELP, 0};

FolderDynamicDialog::FolderDynamicDialog(LPFOLDERDYNAMIC lp_ceFolder, CWnd* pParent /*=NULL*/)
    : CEResizeDialog(FolderDynamicDialog::IDD, pParent) {
  SetWindowSettingsStructure(&Core()->GetWindowsSet()->m_stFolderDynamicEditor);
  mp_dwordToolTips = gToolTips00D;
  //{{AFX_DATA_INIT(FolderDynamicDialog)
  //}}AFX_DATA_INIT
  mp_ceFolder = lp_ceFolder;
  m_csConfiguration = mp_ceFolder->GetConfiguration();
  m_csDescription = mp_ceFolder->GetDescription();
}

void FolderDynamicDialog::DoDataExchange(CDataExchange* pDX) {
  CEResizeDialog::DoDataExchange(pDX);
  //{{AFX_DATA_MAP(FolderDynamicDialog)
  DDX_Control(pDX, IDC_0D_BUTTON_HELP, m_ctrlButtonHelp0D);
  DDX_Text(pDX, IDC_0D_EDIT_CONFIGURATION, m_csConfiguration);
  DDV_MaxChars(pDX, m_csConfiguration, 255);
  DDX_Text(pDX, IDC_0D_EDIT_ROOT, m_csDescription);
  DDV_MaxChars(pDX, m_csDescription, 255);
  //}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(FolderDynamicDialog, CEResizeDialog)
//{{AFX_MSG_MAP(FolderDynamicDialog)
ON_BN_CLICKED(IDC_0D_BUTTON_HELP, OnButtonHelp)
ON_BN_CLICKED(IDC_0D_BUTTON_BROWSE, OnButtonBrowse)
ON_EN_CHANGE(IDC_0D_EDIT_CONFIGURATION, ConfigurationChanged)
//}}AFX_MSG_MAP
END_MESSAGE_MAP()

BOOL FolderDynamicDialog::OnInitDialog() {
  CEResizeDialog::OnInitDialog();

  Core()->GetLanguage()->OnInitWindow(this, gControls00D);

  m_ctrlButtonHelp0D.SetIcon(IDI_ICON_HELP_SMALL);

  ShowPreview();

  return TRUE;
}

void FolderDynamicDialog::OnButtonHelp() {
  ShellExecute(GetDesktopWindow()->m_hWnd,
               _T( "open" ),
               _T( "HH.EXE" ),
               _T( "ms-its:backuptime.chm::/html/folder-dynamic-editor.html" ),
               NULL,
               SW_SHOWDEFAULT);
}

void FolderDynamicDialog::OnOK() {
  if (!UpdateData())
    return;
  if (m_csConfiguration.IsEmpty()) {
    Core()->GetLanguage()->Warning(0x1C);
  } else {
    if (m_csDescription.IsEmpty()) {
      Core()->GetLanguage()->Warning(0x1D);
    } else {
      mp_ceFolder->SetConfiguration(m_csConfiguration);
      mp_ceFolder->SetDescription(m_csDescription);
      CEResizeDialog::OnOK();
    }
  }
}

void FolderDynamicDialog::OnCancel() {
  CEResizeDialog::OnCancel();
}

void FolderDynamicDialog::OnButtonBrowse() {
  CString l_csFolder;
  if (CEFile::PickTheFolder(AfxGetMainWnd(), &l_csFolder)) {
    m_csDescription = l_csFolder;
    SetDlgItemText(IDC_0D_EDIT_ROOT, m_csDescription);
    ShowPreview();
  }
}

// need to catch the erros in time formattiong CRT
void emptyInvalidParameterHandler(const wchar_t*, const wchar_t*, const wchar_t*, unsigned int, uintptr_t) {
  // do nothing
}

void FolderDynamicDialog::ShowPreview() {
  UpdateData();
  CTime l_mfcTime;
  l_mfcTime = CTime::GetCurrentTime();
  CString l_csPreview(L" "), l_csConfiguration;
  l_csPreview += m_csDescription;
  CEHelper::CompleteSlash(&l_csPreview);
  //
  // _tcsftime
  // set new handler to catch formatting errors
  _invalid_parameter_handler oldHandler, newHandler;
  newHandler = emptyInvalidParameterHandler;
  oldHandler = _set_invalid_parameter_handler(newHandler);
  //
  l_csConfiguration = l_mfcTime.Format(m_csConfiguration);
  //
  // restore original handler
  _set_invalid_parameter_handler(oldHandler);
  //
  CEFile::ReplaceBadSymbols(&l_csConfiguration);
  l_csPreview += l_csConfiguration;
  SetDlgItemText(IDC_0D_STATIC_03, l_csPreview);
}

void FolderDynamicDialog::ConfigurationChanged() {
  ShowPreview();
}

void FolderDynamicDialog::ReCalculateLayout() {
  int l_intDx, l_intDy;
  GetNewOffset(l_intDx, l_intDy);

  MoveSizeLeft(IDC_0D_BUTTON_HELP, l_intDx);
  MoveSizeLeft(IDC_0D_BUTTON_BROWSE, l_intDx);
  MoveSizeWidth(IDC_0D_EDIT_ROOT, l_intDx);
  MoveSizeWidth(IDC_0D_EDIT_CONFIGURATION, l_intDx);
  MoveSizeWidth(IDC_0D_STATIC_03, l_intDx);
  MoveSizeTopWidth(IDC_0D_STATIC_SEPARATOR, l_intDy, l_intDx);
  MoveSizePos(IDOK, l_intDx, l_intDy);
  MoveSizePos(IDCANCEL, l_intDx, l_intDy);

  InvalidateAllControls();
}
