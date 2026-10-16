// Document modified at : Sunday, January 24, 2010 4:03:06 AM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"

#include "folder_custom_dialog.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif


DWORD g_controls00_f[] = {LNG_CUSTOM_FOLDER_SET_HERE_A_CUSTOM_FOLDER_INFO,
                          IDC_0F_STATIC_00,
                          LNG_COMMON_OK,
                          IDOK,
                          LNG_COMMON_CANCEL,
                          IDCANCEL,
                          LNG_CUSTOM_FOLDER_REGISTRY_ROOT,
                          IDC_0F_STATIC_01,
                          LNG_CUSTOM_FOLDER_VALUE_NAME,
                          IDC_0F_STATIC_02,
                          LNG_CUSTOM_FOLDER_CONFIGURATION_STRING,
                          IDC_0F_STATIC_03,
                          LNG_CUSTOM_FOLDER_FOLDER_NAME_PREVIEW,
                          IDC_0F_STATIC_04,
                          LNG_CUSTOM_FOLDER_ADDITIONAL_PATH_TO_RESULT,
                          IDC_0F_STATIC_05,
                          LNG_CUSTOM_FOLDER_PATH_IN_THE_REGISTRY,
                          IDC_0F_STATIC_06,
                          LNG_COMMON_IMPORT,
                          IDC_0F_BUTTON_IMPORT,
                          LNG_COMMON_EXPORT,
                          IDC_0F_BUTTON_EXPORT,
                          LNG_CUSTOM_FOLDER_TAKE_IT_FROM_THE_REGISTRY,
                          IDC_0F_RADIO_REGISTRY,
                          LNG_CUSTOM_FOLDER_ENVIRONMENT_VALUE,
                          IDC_0F_RADIO_ENVIRONMENT,
                          LNG_CUSTOM_FOLDER_EVENT_RESULT_PATH,
                          IDC_0F_RADIO_EVENT,
                          0};

DWORD g_tool_tips00_f[] = {LNG_TOOLTIP_COMMON_HELP_BUTTON, IDC_0F_BUTTON_HELP, 0};

FolderCustomDialog::FolderCustomDialog(FolderCustomPointer folder, CWnd* parent_window /*=NULL*/)
    : CEResizeDialog(FolderCustomDialog::IDD, parent_window) {
  SetWindowSettingsStructure(&Core()->GetWindowsSet()->folder_custom_editor_);
  tool_tips_ = g_tool_tips00_f;
  folder_ = folder;
  //{{AFX_DATA_INIT(FolderCustomDialog)
  //}}AFX_DATA_INIT

  // alias is not set because in use
  description_ = folder_->GetDescription();
  if (folder_->GetCustomType() == CustomFolderType::ENVIRONMENT) {
    environment_config_ = folder_->GetConfiguration();
  } else if (folder_->GetCustomType() == CustomFolderType::REGISTRY) {
    registry_path_ = folder_->GetConfiguration();
  } else if (folder_->GetCustomType() == CustomFolderType::EVENT_RESULT) {
    event_config_ = folder_->GetConfiguration();
  }
}

void FolderCustomDialog::DoDataExchange(CDataExchange* data_exchange) {
  CEResizeDialog::DoDataExchange(data_exchange);
  //{{AFX_DATA_MAP(FolderCustomDialog)
  DDX_Control(data_exchange, IDC_0F_BUTTON_HELP, button_help0_f_);
  DDX_Control(data_exchange, IDC_0F_COMBO_HKEY, combo_hkey_);
  DDX_Text(data_exchange, IDC_0F_EDIT_VALUE, description_);
  DDV_MaxChars(data_exchange, description_, 256);
  DDX_Text(data_exchange, IDC_0F_EDIT_ENV_CONFIG, environment_config_);
  DDV_MaxChars(data_exchange, environment_config_, 256);
  DDX_Text(data_exchange, IDC_0F_EDIT_CONFIG_EVENT, event_config_);
  DDV_MaxChars(data_exchange, event_config_, 256);
  DDX_Text(data_exchange, IDC_0F_EDIT_KEY_PATH, registry_path_);
  DDV_MaxChars(data_exchange, registry_path_, 256);
  //}}AFX_DATA_MAP
}

BEGIN_MESSAGE_MAP(FolderCustomDialog, CEResizeDialog)
//{{AFX_MSG_MAP(FolderCustomDialog)
ON_BN_CLICKED(IDC_0F_BUTTON_HELP, &FolderCustomDialog::OnButtonHelp)
ON_BN_CLICKED(IDC_0F_BUTTON_IMPORT, &FolderCustomDialog::OnButtonImport)
ON_BN_CLICKED(IDC_0F_BUTTON_EXPORT, &FolderCustomDialog::OnButtonExport)
ON_CBN_SELCHANGE(IDC_0F_COMBO_HKEY, &FolderCustomDialog::ShowPreview)
ON_EN_CHANGE(IDC_0F_EDIT_VALUE, &FolderCustomDialog::ShowPreview)
ON_EN_CHANGE(IDC_0F_EDIT_ENV_CONFIG, &FolderCustomDialog::ShowPreview)
ON_EN_CHANGE(IDC_0F_EDIT_KEY_PATH, &FolderCustomDialog::ShowPreview)
ON_EN_CHANGE(IDC_0F_EDIT_CONFIG_EVENT, &FolderCustomDialog::ShowPreview)
ON_BN_CLICKED(IDC_0F_RADIO_ENVIRONMENT, &FolderCustomDialog::ShowPreview)
ON_BN_CLICKED(IDC_0F_RADIO_EVENT, &FolderCustomDialog::ShowPreview)
ON_BN_CLICKED(IDC_0F_RADIO_REGISTRY, &FolderCustomDialog::ShowPreview)
//}}AFX_MSG_MAP
END_MESSAGE_MAP()

BOOL FolderCustomDialog::OnInitDialog() {
  CEResizeDialog::OnInitDialog();

  custom_type_new_ = folder_->GetCustomType();

  if (folder_->GetCustomType() == CustomFolderType::ENVIRONMENT) {
    CheckRadioButton(IDC_0F_RADIO_ENVIRONMENT, IDC_0F_RADIO_EVENT, IDC_0F_RADIO_ENVIRONMENT);
  } else if (folder_->GetCustomType() == CustomFolderType::REGISTRY) {
    CheckRadioButton(IDC_0F_RADIO_ENVIRONMENT, IDC_0F_RADIO_EVENT, IDC_0F_RADIO_REGISTRY);
  } else if (folder_->GetCustomType() == CustomFolderType::EVENT_RESULT) {
    CheckRadioButton(IDC_0F_RADIO_ENVIRONMENT, IDC_0F_RADIO_EVENT, IDC_0F_RADIO_EVENT);
  }

  /*
  m_ctrlRegistryData.AddControlToList( IDC_0F_STATIC_01 );
  m_ctrlRegistryData.AddControlToList( IDC_0F_STATIC_02 );
  m_ctrlRegistryData.AddControlToList( IDC_0F_COMBO_HKEY );
  m_ctrlRegistryData.AddControlToList( IDC_0F_EDIT_VALUE );
  */
  combo_hkey_.SetCurSel(folder_->GetHkey());

  Core()->GetLanguage()->OnInitWindow(this, g_controls00_f);

  button_help0_f_.SetIcon(IDI_ICON_HELP_SMALL);

  // update enabled/disabled controls
  RadioSelectorChagned();

  // generate initial preview
  ShowPreview();

  return TRUE;
}

void FolderCustomDialog::OnOK() {
  if (!UpdateData())
    return;
  CString config_new = RadioSelectorChagned();
  if (config_new.IsEmpty() && IsDlgButtonChecked(IDC_0F_RADIO_EVENT) != BST_CHECKED) {
    Core()->GetLanguage()->Warning(LNG_MESSAGE_CONFIGURATION_STRING_CANNOT_BE_EMPTY);
  } else {
    // alias is not set because in use
    folder_->SetCustomType(custom_type_new_);
    folder_->SetConfiguration(config_new);
    folder_->SetDescription(description_);
    folder_->SetHkey(BYTE(combo_hkey_.GetCurSel()));

    CEResizeDialog::OnOK();
  }
}

void FolderCustomDialog::OnButtonHelp() {
  ShellExecute(GetDesktopWindow()->m_hWnd,
               _T( "open" ),
               _T( "HH.EXE" ),
               _T( "ms-its:backuptime.chm::/html/folder-custom-editor.html" ),
               NULL,
               SW_SHOWDEFAULT);
}

void FolderCustomDialog::OnButtonImport() {
  /*
  FolderCustom l_ceFolder;
  BOOL result = FALSE;
  CFileDialog l_mfcDialog( TRUE, _T( "btf" ), _T( "Untited.btf" ), OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST |
  OFN_ENABLESIZING | OFN_NOCHANGEDIR | OFN_EXPLORER, _T( "BackUpTime folders (*.btf)|*.btf|" ), this ); if ( l_mfcDialog.DoModal() == IDOK )
  {
    CString l_csFile = l_mfcDialog.GetPathName();
    try
    {
      CFile l_mfcFileStore;
      if ( l_mfcFileStore.Open( l_csFile, CFile::modeRead | CFile::modeCreate | CFile::modeNoTruncate | CFile::shareExclusive ))
      {
        if ( l_mfcFileStore.GetLength() > 2 )
        {
          CArchive l_mfcArchive( &l_mfcFileStore, CArchive::load );
          l_ceFolder.Serialize( &l_mfcArchive );
          l_mfcArchive.Close();
          result = TRUE;
        }
      }
      l_mfcFileStore.Close();
    }
    catch ( ... )
    {
      Core()->GetLanguage()->Warning(LNG_MESSAGE_CANNOT_LOAD_THE_SETTINGS_FILE, l_csFile );
    }
  }

  if ( result )
  {
    *mp_ceFolder = l_ceFolder;
    m_csDescription = mp_ceFolder->GetDescription();
    m_csConfiguration = mp_ceFolder->GetConfiguration();
    m_ctrlRegistryData.SetCheck( l_ceFolder.GetRegMode());
    m_mfcComboHkey.SetCurSel( mp_ceFolder->GetHkey());
    UpdateData( FALSE );
    ShowPreview();
  }
  */
}

void FolderCustomDialog::OnButtonExport() {
  /*
  UpdateData();
  FolderCustom l_ceFolder;
  l_ceFolder = *mp_ceFolder;
  l_ceFolder.SetConfiguration( m_csConfiguration );
  l_ceFolder.SetDescription( m_csDescription );
  l_ceFolder.SetRegMode( m_ctrlRegistryData.GetCheck());
  l_ceFolder.SetHkey( BYTE( m_mfcComboHkey.GetCurSel()));

  CFileDialog l_mfcDialog( FALSE, _T( "btf" ), _T( "Untited.btf" ), OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST | OFN_ENABLESIZING |
  OFN_NOCHANGEDIR | OFN_EXPLORER, _T( "BackUpTime folders (*.btf)|*.btf||" ), this ); if ( l_mfcDialog.DoModal() == IDOK )
  {
    CString l_csFile = l_mfcDialog.GetPathName();
    try
    {
      CFile l_mfcFileStore;
      if ( l_mfcFileStore.Open( l_csFile, CFile::modeWrite | CFile::modeCreate | CFile::shareExclusive ))
      {
        l_csFile = l_ceFolder.GetAlias();
        l_ceFolder.SetAlias( _T( "" ));
        CArchive l_mfcArchive( &l_mfcFileStore, CArchive::store );
        l_ceFolder.Serialize( &l_mfcArchive );
        l_mfcArchive.Close();
        l_ceFolder.SetAlias( l_csFile );
      }
      l_mfcFileStore.Close();
    }
    catch ( ... )
    {
      Core()->GetLanguage()->Warning(LNG_MESSAGE_CANNOT_LOAD_THE_SETTINGS_FILE, l_csFile );
    }
  }
  */
}

void FolderCustomDialog::ShowPreview() {
  UpdateData();
  SetDlgItemText(IDC_0F_EDIT_PREVIEW,
                 folder_->MakePreview(custom_type_new_, description_, RadioSelectorChagned(), BYTE(combo_hkey_.GetCurSel())));
}

CString FolderCustomDialog::RadioSelectorChagned() {
  CString config_new;

  if (IsDlgButtonChecked(IDC_0F_RADIO_ENVIRONMENT) == BST_CHECKED) {
    custom_type_new_ = CustomFolderType::ENVIRONMENT;
    config_new = environment_config_;
    EnableControl(IDC_0F_EDIT_ENV_CONFIG, true);
    EnableControl(IDC_0F_EDIT_KEY_PATH, false);
    EnableControl(IDC_0F_EDIT_CONFIG_EVENT, false);
    EnableControl(IDC_0F_COMBO_HKEY, false);
    EnableControl(IDC_0F_EDIT_VALUE, false);
  } else if (IsDlgButtonChecked(IDC_0F_RADIO_REGISTRY) == BST_CHECKED) {
    custom_type_new_ = CustomFolderType::REGISTRY;
    config_new = registry_path_;

    EnableControl(IDC_0F_EDIT_ENV_CONFIG, false);
    EnableControl(IDC_0F_EDIT_KEY_PATH, true);
    EnableControl(IDC_0F_EDIT_CONFIG_EVENT, false);
    EnableControl(IDC_0F_COMBO_HKEY, true);
    EnableControl(IDC_0F_EDIT_VALUE, true);
  } else if (IsDlgButtonChecked(IDC_0F_RADIO_EVENT) == BST_CHECKED) {
    custom_type_new_ = CustomFolderType::EVENT_RESULT;
    config_new = event_config_;

    EnableControl(IDC_0F_EDIT_ENV_CONFIG, false);
    EnableControl(IDC_0F_EDIT_KEY_PATH, false);
    EnableControl(IDC_0F_EDIT_CONFIG_EVENT, true);
    EnableControl(IDC_0F_COMBO_HKEY, false);
    EnableControl(IDC_0F_EDIT_VALUE, false);
  }

  return config_new;
}

/*
void FolderCustomDialog::OnCheckRegistry()
{
  UpdateData();
  CString l_csPreview;
  if ( m_ctrlRegistryData.GetCheck())
  {
    Core()->GetLanguage()->GetString(LNG_CUSTOM_FOLDER_PATH_IN_THE_REGISTRY, &l_csPreview );
  }
  else
  {
    Core()->GetLanguage()->GetString(LNG_CUSTOM_FOLDER_CONFIGURATION_STRING, &l_csPreview );
  }
  SetDlgItemText( IDC_0F_STATIC_03, l_csPreview );
}
*/

void FolderCustomDialog::EnableControl(UINT control_id, BOOL enable) {
  HWND window;
  GetDlgItem(control_id, &window);
  if (window != NULL) {
    ::EnableWindow(window, enable);
  }
}

void FolderCustomDialog::ReCalculateLayout() {
  int horizontal_offset, vertical_offset;
  GetNewOffset(horizontal_offset, vertical_offset);

  MoveSizeLeft(IDC_0F_BUTTON_HELP, horizontal_offset);
  MoveSizeWidth(IDC_0F_COMBO_HKEY, horizontal_offset);
  MoveSizeWidth(IDC_0F_EDIT_VALUE, horizontal_offset);

  MoveSizeWidth(IDC_0F_EDIT_ENV_CONFIG, horizontal_offset);
  MoveSizeWidth(IDC_0F_EDIT_KEY_PATH, horizontal_offset);
  MoveSizeWidth(IDC_0F_EDIT_CONFIG_EVENT, horizontal_offset);

  MoveSizeWidth(IDC_0F_EDIT_PREVIEW, horizontal_offset);
  MoveSizeTopWidth(IDC_0F_STATIC_SEPARATOR, vertical_offset, horizontal_offset);
  MoveSizePos(IDOK, horizontal_offset, vertical_offset);
  MoveSizePos(IDCANCEL, horizontal_offset, vertical_offset);
  MoveSizeTop(IDC_0F_BUTTON_EXPORT, vertical_offset);
  MoveSizeTop(IDC_0F_BUTTON_IMPORT, vertical_offset);

  InvalidateAllControls();
}
