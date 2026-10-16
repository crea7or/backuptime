// Document modified at : Sunday, January 24, 2010 4:12:20 AM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"

#include "folder_dynamic_dialog.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif


DWORD g_controls00_d[] = {LNG_DYNAMIC_FOLDER_SELECT_THE_ROOT_FOLDER_FOR_THE_DYNAMIC_FOLDER,
                          IDC_0D_STATIC_00,
                          LNG_COMMON_OK,
                          IDOK,
                          LNG_COMMON_CANCEL,
                          IDCANCEL,
                          LNG_COMMON_BROWSE,
                          IDC_0D_BUTTON_BROWSE,
                          LNG_DYNAMIC_FOLDER_TYPE_A_CONFIGURATION_STRING,
                          IDC_0D_STATIC_01,
                          LNG_DYNAMIC_FOLDER_DYNAMIC_NAME_PREVIEW,
                          IDC_0D_STATIC_02,
                          0};

DWORD g_tool_tips00_d[] = {LNG_TOOLTIP_COMMON_HELP_BUTTON, IDC_0D_BUTTON_HELP, 0};

FolderDynamicDialog::FolderDynamicDialog(FolderDynamicPointer folder, CWnd* parent_window /*=NULL*/)
    : CEResizeDialog(FolderDynamicDialog::IDD, parent_window) {
  SetWindowSettingsStructure(&Core()->GetWindowsSet()->folder_dynamic_editor_);
  tool_tips_ = g_tool_tips00_d;
  //{{AFX_DATA_INIT(FolderDynamicDialog)
  //}}AFX_DATA_INIT
  folder_ = folder;
  configuration_ = folder_->GetConfiguration();
  description_ = folder_->GetDescription();
}

void FolderDynamicDialog::DoDataExchange(CDataExchange* data_exchange) {
  CEResizeDialog::DoDataExchange(data_exchange);
  //{{AFX_DATA_MAP(FolderDynamicDialog)
  DDX_Control(data_exchange, IDC_0D_BUTTON_HELP, button_help0_d_);
  DDX_Text(data_exchange, IDC_0D_EDIT_CONFIGURATION, configuration_);
  DDV_MaxChars(data_exchange, configuration_, 255);
  DDX_Text(data_exchange, IDC_0D_EDIT_ROOT, description_);
  DDV_MaxChars(data_exchange, description_, 255);
  //}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(FolderDynamicDialog, CEResizeDialog)
//{{AFX_MSG_MAP(FolderDynamicDialog)
ON_BN_CLICKED(IDC_0D_BUTTON_HELP, &FolderDynamicDialog::OnButtonHelp)
ON_BN_CLICKED(IDC_0D_BUTTON_BROWSE, &FolderDynamicDialog::OnButtonBrowse)
ON_EN_CHANGE(IDC_0D_EDIT_CONFIGURATION, &FolderDynamicDialog::ConfigurationChanged)
//}}AFX_MSG_MAP
END_MESSAGE_MAP()

BOOL FolderDynamicDialog::OnInitDialog() {
  CEResizeDialog::OnInitDialog();

  Core()->GetLanguage()->OnInitWindow(this, g_controls00_d);

  button_help0_d_.SetIcon(IDI_ICON_HELP_SMALL);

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
  if (configuration_.IsEmpty()) {
    Core()->GetLanguage()->Warning(LNG_MESSAGE_CONFIGURATION_STRING_CANNOT_BE_EMPTY);
  } else {
    if (description_.IsEmpty()) {
      Core()->GetLanguage()->Warning(LNG_MESSAGE_ROOT_FOLDER_CANNOT_BE_EMPTY);
    } else {
      folder_->SetConfiguration(configuration_);
      folder_->SetDescription(description_);
      CEResizeDialog::OnOK();
    }
  }
}

void FolderDynamicDialog::OnCancel() {
  CEResizeDialog::OnCancel();
}

void FolderDynamicDialog::OnButtonBrowse() {
  CString folder;
  if (CEFile::PickTheFolder(AfxGetMainWnd(), &folder)) {
    description_ = folder;
    SetDlgItemText(IDC_0D_EDIT_ROOT, description_);
    ShowPreview();
  }
}

// need to catch the erros in time formattiong CRT
void emptyInvalidParameterHandler(const wchar_t*, const wchar_t*, const wchar_t*, unsigned int, uintptr_t) {
  // do nothing
}

void FolderDynamicDialog::ShowPreview() {
  UpdateData();
  CTime time;
  time = CTime::GetCurrentTime();
  CString preview(L" "), configuration;
  preview += description_;
  CEHelper::CompleteSlash(&preview);
  //
  // _tcsftime
  // set new handler to catch formatting errors
  _invalid_parameter_handler old_handler, new_handler;
  new_handler = emptyInvalidParameterHandler;
  old_handler = _set_invalid_parameter_handler(new_handler);
  //
  configuration = time.Format(configuration_);
  //
  // restore original handler
  _set_invalid_parameter_handler(old_handler);
  //
  CEFile::ReplaceBadSymbols(&configuration);
  preview += configuration;
  SetDlgItemText(IDC_0D_STATIC_03, preview);
}

void FolderDynamicDialog::ConfigurationChanged() {
  ShowPreview();
}

void FolderDynamicDialog::ReCalculateLayout() {
  int horizontal_offset, vertical_offset;
  GetNewOffset(horizontal_offset, vertical_offset);

  MoveSizeLeft(IDC_0D_BUTTON_HELP, horizontal_offset);
  MoveSizeLeft(IDC_0D_BUTTON_BROWSE, horizontal_offset);
  MoveSizeWidth(IDC_0D_EDIT_ROOT, horizontal_offset);
  MoveSizeWidth(IDC_0D_EDIT_CONFIGURATION, horizontal_offset);
  MoveSizeWidth(IDC_0D_STATIC_03, horizontal_offset);
  MoveSizeTopWidth(IDC_0D_STATIC_SEPARATOR, vertical_offset, horizontal_offset);
  MoveSizePos(IDOK, horizontal_offset, vertical_offset);
  MoveSizePos(IDCANCEL, horizontal_offset, vertical_offset);

  InvalidateAllControls();
}
