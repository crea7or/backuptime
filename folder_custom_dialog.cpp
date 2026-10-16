// Document modified at : Sunday, January 24, 2010 4:03:06 AM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"

#include "folder_custom_dialog.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

#define THIS_WND 0x0F

DWORD gControls00F[] = {0x0F00, IDC_0F_STATIC_00,
                        0x0200, IDOK,
                        0x0201, IDCANCEL,
                        0x0F01, IDC_0F_STATIC_01,
                        0x0F02, IDC_0F_STATIC_02,
                        0x0F03, IDC_0F_STATIC_03,
                        0x0F04, IDC_0F_STATIC_04,
                        0x0F09, IDC_0F_STATIC_05,
                        0x0F06, IDC_0F_STATIC_06,
                        0x020B, IDC_0F_BUTTON_IMPORT,
                        0x020C, IDC_0F_BUTTON_EXPORT,
                        0x0F05, IDC_0F_RADIO_REGISTRY,
                        0x0F07, IDC_0F_RADIO_ENVIRONMENT,
                        0x0F08, IDC_0F_RADIO_EVENT,
                        0};

DWORD gToolTips00F[] = {0xA000, IDC_0F_BUTTON_HELP, 0};

FolderCustomDialog::FolderCustomDialog(LPFOLDERCUSTOM lp_ceFolder, CWnd* pParent /*=NULL*/)
    : CEResizeDialog(FolderCustomDialog::IDD, pParent) {
  SetWindowSettingsStructure(&Core()->GetWindowsSet()->m_stFolderCustomEditor);
  mp_dwordToolTips = gToolTips00F;
  mp_ceFolder = lp_ceFolder;
  //{{AFX_DATA_INIT(FolderCustomDialog)
  //}}AFX_DATA_INIT

  // alias is not set because in use
  m_csDescription = mp_ceFolder->GetDescription();
  if (mp_ceFolder->GetCustomType() == CUSTOM_FOLDER_TYPE::ENVIRONMENT) {
    m_csEnvironmentConfig = mp_ceFolder->GetConfiguration();
  } else if (mp_ceFolder->GetCustomType() == CUSTOM_FOLDER_TYPE::REGISTRY) {
    m_csRegistryPath = mp_ceFolder->GetConfiguration();
  } else if (mp_ceFolder->GetCustomType() == CUSTOM_FOLDER_TYPE::EVENT_RESULT) {
    m_csEventConfig = mp_ceFolder->GetConfiguration();
  }
}

void FolderCustomDialog::DoDataExchange(CDataExchange* pDX) {
  CEResizeDialog::DoDataExchange(pDX);
  //{{AFX_DATA_MAP(FolderCustomDialog)
  DDX_Control(pDX, IDC_0F_BUTTON_HELP, m_ctrlButtonHelp0F);
  DDX_Control(pDX, IDC_0F_COMBO_HKEY, m_mfcComboHkey);
  DDX_Text(pDX, IDC_0F_EDIT_VALUE, m_csDescription);
  DDV_MaxChars(pDX, m_csDescription, 256);
  DDX_Text(pDX, IDC_0F_EDIT_ENV_CONFIG, m_csEnvironmentConfig);
  DDV_MaxChars(pDX, m_csEnvironmentConfig, 256);
  DDX_Text(pDX, IDC_0F_EDIT_CONFIG_EVENT, m_csEventConfig);
  DDV_MaxChars(pDX, m_csEventConfig, 256);
  DDX_Text(pDX, IDC_0F_EDIT_KEY_PATH, m_csRegistryPath);
  DDV_MaxChars(pDX, m_csRegistryPath, 256);
  //}}AFX_DATA_MAP
}

BEGIN_MESSAGE_MAP(FolderCustomDialog, CEResizeDialog)
//{{AFX_MSG_MAP(FolderCustomDialog)
ON_BN_CLICKED(IDC_0F_BUTTON_HELP, OnButtonHelp)
ON_BN_CLICKED(IDC_0F_BUTTON_IMPORT, OnButtonImport)
ON_BN_CLICKED(IDC_0F_BUTTON_EXPORT, OnButtonExport)
ON_CBN_SELCHANGE(IDC_0F_COMBO_HKEY, ShowPreview)
ON_EN_CHANGE(IDC_0F_EDIT_VALUE, ShowPreview)
ON_EN_CHANGE(IDC_0F_EDIT_ENV_CONFIG, ShowPreview)
ON_EN_CHANGE(IDC_0F_EDIT_KEY_PATH, ShowPreview)
ON_EN_CHANGE(IDC_0F_EDIT_CONFIG_EVENT, ShowPreview)
ON_BN_CLICKED(IDC_0F_RADIO_ENVIRONMENT, ShowPreview)
ON_BN_CLICKED(IDC_0F_RADIO_EVENT, ShowPreview)
ON_BN_CLICKED(IDC_0F_RADIO_REGISTRY, ShowPreview)
//}}AFX_MSG_MAP
END_MESSAGE_MAP()

BOOL FolderCustomDialog::OnInitDialog() {
  CEResizeDialog::OnInitDialog();

  customTypeNew = mp_ceFolder->GetCustomType();

  if (mp_ceFolder->GetCustomType() == CUSTOM_FOLDER_TYPE::ENVIRONMENT) {
    CheckRadioButton(IDC_0F_RADIO_ENVIRONMENT, IDC_0F_RADIO_EVENT, IDC_0F_RADIO_ENVIRONMENT);
  } else if (mp_ceFolder->GetCustomType() == CUSTOM_FOLDER_TYPE::REGISTRY) {
    CheckRadioButton(IDC_0F_RADIO_ENVIRONMENT, IDC_0F_RADIO_EVENT, IDC_0F_RADIO_REGISTRY);
  } else if (mp_ceFolder->GetCustomType() == CUSTOM_FOLDER_TYPE::EVENT_RESULT) {
    CheckRadioButton(IDC_0F_RADIO_ENVIRONMENT, IDC_0F_RADIO_EVENT, IDC_0F_RADIO_EVENT);
  }

  /*
  m_ctrlRegistryData.AddControlToList( IDC_0F_STATIC_01 );
  m_ctrlRegistryData.AddControlToList( IDC_0F_STATIC_02 );
  m_ctrlRegistryData.AddControlToList( IDC_0F_COMBO_HKEY );
  m_ctrlRegistryData.AddControlToList( IDC_0F_EDIT_VALUE );
  */
  m_mfcComboHkey.SetCurSel(mp_ceFolder->GetHkey());

  Core()->GetLanguage()->OnInitWindow(this, gControls00F);

  m_ctrlButtonHelp0F.SetIcon(IDI_ICON_HELP_SMALL);

  // update enabled/disabled controls
  RadioSelectorChagned();

  // generate initial preview
  ShowPreview();

  return TRUE;
}

void FolderCustomDialog::OnOK() {
  if (!UpdateData())
    return;
  CString configNew = RadioSelectorChagned();
  if (configNew.IsEmpty() && IsDlgButtonChecked(IDC_0F_RADIO_EVENT) != BST_CHECKED) {
    Core()->GetLanguage()->Warning(0x1C);
  } else {
    // alias is not set because in use
    mp_ceFolder->SetCustomType(customTypeNew);
    mp_ceFolder->SetConfiguration(configNew);
    mp_ceFolder->SetDescription(m_csDescription);
    mp_ceFolder->SetHkey(BYTE(m_mfcComboHkey.GetCurSel()));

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
      Core()->GetLanguage()->Warning( 0x1B, l_csFile );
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
      Core()->GetLanguage()->Warning( 0x1B, l_csFile );
    }
  }
  */
}

void FolderCustomDialog::ShowPreview() {
  UpdateData();
  SetDlgItemText(IDC_0F_EDIT_PREVIEW,
                 mp_ceFolder->MakePreview(customTypeNew, m_csDescription, RadioSelectorChagned(), BYTE(m_mfcComboHkey.GetCurSel())));
}

CString FolderCustomDialog::RadioSelectorChagned() {
  CString configNew;

  if (IsDlgButtonChecked(IDC_0F_RADIO_ENVIRONMENT) == BST_CHECKED) {
    customTypeNew = CUSTOM_FOLDER_TYPE::ENVIRONMENT;
    configNew = m_csEnvironmentConfig;
    EnableControl(IDC_0F_EDIT_ENV_CONFIG, true);
    EnableControl(IDC_0F_EDIT_KEY_PATH, false);
    EnableControl(IDC_0F_EDIT_CONFIG_EVENT, false);
    EnableControl(IDC_0F_COMBO_HKEY, false);
    EnableControl(IDC_0F_EDIT_VALUE, false);
  } else if (IsDlgButtonChecked(IDC_0F_RADIO_REGISTRY) == BST_CHECKED) {
    customTypeNew = CUSTOM_FOLDER_TYPE::REGISTRY;
    configNew = m_csRegistryPath;

    EnableControl(IDC_0F_EDIT_ENV_CONFIG, false);
    EnableControl(IDC_0F_EDIT_KEY_PATH, true);
    EnableControl(IDC_0F_EDIT_CONFIG_EVENT, false);
    EnableControl(IDC_0F_COMBO_HKEY, true);
    EnableControl(IDC_0F_EDIT_VALUE, true);
  } else if (IsDlgButtonChecked(IDC_0F_RADIO_EVENT) == BST_CHECKED) {
    customTypeNew = CUSTOM_FOLDER_TYPE::EVENT_RESULT;
    configNew = m_csEventConfig;

    EnableControl(IDC_0F_EDIT_ENV_CONFIG, false);
    EnableControl(IDC_0F_EDIT_KEY_PATH, false);
    EnableControl(IDC_0F_EDIT_CONFIG_EVENT, true);
    EnableControl(IDC_0F_COMBO_HKEY, false);
    EnableControl(IDC_0F_EDIT_VALUE, false);
  }

  return configNew;
}

/*
void FolderCustomDialog::OnCheckRegistry()
{
  UpdateData();
  CString l_csPreview;
  if ( m_ctrlRegistryData.GetCheck())
  {
    Core()->GetLanguage()->GetString( 0x0F, 0x06, &l_csPreview );
  }
  else
  {
    Core()->GetLanguage()->GetString( 0x0F, 0x03, &l_csPreview );
  }
  SetDlgItemText( IDC_0F_STATIC_03, l_csPreview );
}
*/

void FolderCustomDialog::EnableControl(UINT controlId, BOOL enable) {
  HWND window;
  GetDlgItem(controlId, &window);
  if (window != NULL) {
    ::EnableWindow(window, enable);
  }
}

void FolderCustomDialog::ReCalculateLayout() {
  int l_intDx, l_intDy;
  GetNewOffset(l_intDx, l_intDy);

  MoveSizeLeft(IDC_0F_BUTTON_HELP, l_intDx);
  MoveSizeWidth(IDC_0F_COMBO_HKEY, l_intDx);
  MoveSizeWidth(IDC_0F_EDIT_VALUE, l_intDx);

  MoveSizeWidth(IDC_0F_EDIT_ENV_CONFIG, l_intDx);
  MoveSizeWidth(IDC_0F_EDIT_KEY_PATH, l_intDx);
  MoveSizeWidth(IDC_0F_EDIT_CONFIG_EVENT, l_intDx);

  MoveSizeWidth(IDC_0F_EDIT_PREVIEW, l_intDx);
  MoveSizeTopWidth(IDC_0F_STATIC_SEPARATOR, l_intDy, l_intDx);
  MoveSizePos(IDOK, l_intDx, l_intDy);
  MoveSizePos(IDCANCEL, l_intDx, l_intDy);
  MoveSizeTop(IDC_0F_BUTTON_EXPORT, l_intDy);
  MoveSizeTop(IDC_0F_BUTTON_IMPORT, l_intDy);

  InvalidateAllControls();
}
