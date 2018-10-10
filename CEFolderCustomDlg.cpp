// Document modified at : Sunday, January 24, 2010 4:03:06 AM , by user : Pavel Sokolov , from computer : CREA7OR
// CEFolderCustomDlg.cpp : implementation file
#include "stdafx.h"
#include "CEFolderCustomDlg.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

#define THIS_WND	0x0F

DWORD gControls00F[] =
{
  0x0F00, IDC_0F_STATIC_00,
  0x0200, IDOK,
  0x0201, IDCANCEL,
  0x0F01, IDC_0F_STATIC_01,
  0x0F02, IDC_0F_STATIC_02,
  0x0F03, IDC_0F_STATIC_03,
  0x0F04, IDC_0F_STATIC_04,
  0x020B, IDC_0F_BUTTON_IMPORT,
  0x020C, IDC_0F_BUTTON_EXPORT,
  0x0F05, IDC_0F_CHECK_REGISTRY,
  0
};

DWORD gToolTips00F[] =
{
  0xA000, IDC_0F_BUTTON_HELP,
  0
};

CEFolderCustomDlg::CEFolderCustomDlg( LPFOLDERCUSTOM lp_ceFolder, CWnd* pParent /*=NULL*/ ) : CEResizeDialog( CEFolderCustomDlg::IDD, pParent )
{
  SetWindowSettingsStructure( &Core()->GetWindowsSet()->m_stFolderCustomEditor );
  mp_dwordToolTips = gToolTips00F;
  mp_ceFolder = lp_ceFolder;
  //{{AFX_DATA_INIT(CEFolderCustomDlg)
  //}}AFX_DATA_INIT
  m_csDescription = mp_ceFolder->GetDescription();
  m_csConfiguration = mp_ceFolder->GetConfiguration();
}


void CEFolderCustomDlg::DoDataExchange( CDataExchange* pDX )
{
  CEResizeDialog::DoDataExchange( pDX );
  //{{AFX_DATA_MAP(CEFolderCustomDlg)
  DDX_Control( pDX, IDC_0F_BUTTON_HELP, m_ctrlButtonHelp0F );
  DDX_Control( pDX, IDC_0F_COMBO_HKEY, m_mfcComboHkey );
  DDX_Control( pDX, IDC_0F_CHECK_REGISTRY, m_ctrlRegistryData );
  DDX_Text( pDX, IDC_0F_EDIT_VALUE, m_csDescription );
  DDV_MaxChars( pDX, m_csDescription, 256 );
  DDX_Text( pDX, IDC_0F_EDIT_CONFIGURATION, m_csConfiguration );
  DDV_MaxChars( pDX, m_csConfiguration, 256 );
  //}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP( CEFolderCustomDlg, CEResizeDialog )
  //{{AFX_MSG_MAP(CEFolderCustomDlg)
  ON_BN_CLICKED( IDC_0F_BUTTON_HELP, OnButtonHelp )
  ON_BN_CLICKED( IDC_0F_BUTTON_IMPORT, OnButtonImport )
  ON_BN_CLICKED( IDC_0F_BUTTON_EXPORT, OnButtonExport )
  ON_CBN_SELCHANGE( IDC_0F_COMBO_HKEY, ShowPreview )
  ON_BN_CLICKED( IDC_0F_CHECK_REGISTRY, OnCheckRegistry )
  ON_EN_CHANGE( IDC_0F_EDIT_VALUE, ShowPreview )
  ON_EN_CHANGE( IDC_0F_EDIT_CONFIGURATION, ShowPreview )
  //}}AFX_MSG_MAP
END_MESSAGE_MAP()

BOOL CEFolderCustomDlg::OnInitDialog()
{
  CEResizeDialog::OnInitDialog();

  m_ctrlRegistryData.AddControlToList( IDC_0F_STATIC_01 );
  m_ctrlRegistryData.AddControlToList( IDC_0F_STATIC_02 );
  m_ctrlRegistryData.AddControlToList( IDC_0F_COMBO_HKEY );
  m_ctrlRegistryData.AddControlToList( IDC_0F_EDIT_VALUE );
  m_ctrlRegistryData.SetCheck( mp_ceFolder->GetRegMode());
  m_mfcComboHkey.SetCurSel( mp_ceFolder->GetHkey());

  Core()->GetLanguage()->OnInitWindow( this, gControls00F );

  m_ctrlButtonHelp0F.SetIcon( IDI_ICON_HELP_SMALL );

  ShowPreview();



  return TRUE;
}

void CEFolderCustomDlg::OnOK()
{
  UpdateData();
  if ( m_csConfiguration.IsEmpty())
  {
    Core()->GetLanguage()->Warning( 0x1C );
  }
  else
  {
    mp_ceFolder->SetConfiguration( m_csConfiguration );
    mp_ceFolder->SetDescription( m_csDescription );
    mp_ceFolder->SetRegMode( m_ctrlRegistryData.GetCheck());
    mp_ceFolder->SetHkey( BYTE( m_mfcComboHkey.GetCurSel()));
    CEResizeDialog::OnOK();
  }
}

void CEFolderCustomDlg::OnButtonHelp()
{
  ShellExecute( GetDesktopWindow()->m_hWnd, _T( "open" ), _T( "HH.EXE" ), _T( "ms-its:backuptime.chm::/html/folder-custom-editor.html" ), NULL, SW_SHOWDEFAULT );
}

void CEFolderCustomDlg::OnButtonImport()
{
  CEFolderCustom l_ceFolder;
  BOOL l_boolResult = FALSE;
  CFileDialog l_mfcDialog( TRUE, _T( "btf" ), _T( "Untited.btf" ), OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST | OFN_ENABLESIZING | OFN_NOCHANGEDIR | OFN_EXPLORER, _T( "BackUpTime folders (*.btf)|*.btf|" ), this );
  if ( l_mfcDialog.DoModal() == IDOK )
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
          l_boolResult = TRUE;
        }
      }
      l_mfcFileStore.Close();
    }
    catch ( ... )
    {
      Core()->GetLanguage()->Warning( 0x1B, l_csFile );
    }
  }

  if ( l_boolResult )
  {
    *mp_ceFolder = l_ceFolder;
    m_csDescription = mp_ceFolder->GetDescription();
    m_csConfiguration = mp_ceFolder->GetConfiguration();
    m_ctrlRegistryData.SetCheck( l_ceFolder.GetRegMode());
    m_mfcComboHkey.SetCurSel( mp_ceFolder->GetHkey());
    UpdateData( FALSE );
    ShowPreview();
  }
}

void CEFolderCustomDlg::OnButtonExport()
{
  UpdateData();
  CEFolderCustom l_ceFolder;
  l_ceFolder = *mp_ceFolder;
  l_ceFolder.SetConfiguration( m_csConfiguration );
  l_ceFolder.SetDescription( m_csDescription );
  l_ceFolder.SetRegMode( m_ctrlRegistryData.GetCheck());
  l_ceFolder.SetHkey( BYTE( m_mfcComboHkey.GetCurSel()));

  CFileDialog l_mfcDialog( FALSE, _T( "btf" ), _T( "Untited.btf" ), OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST | OFN_ENABLESIZING | OFN_NOCHANGEDIR | OFN_EXPLORER, _T( "BackUpTime folders (*.btf)|*.btf||" ), this );
  if ( l_mfcDialog.DoModal() == IDOK )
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
}

void CEFolderCustomDlg::ShowPreview()
{
  UpdateData();
  CString l_csPreview;
  mp_ceFolder->MakePreview( &l_csPreview, m_ctrlRegistryData.GetCheck(), m_csDescription, m_csConfiguration, BYTE( m_mfcComboHkey.GetCurSel()));
  SetDlgItemText( IDC_0F_EDIT_PREVIEW, l_csPreview );
}

void CEFolderCustomDlg::OnCheckRegistry()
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


void  CEFolderCustomDlg::ReCalculateLayout()
{
  int l_intDx, l_intDy;
  GetNewOffset( l_intDx, l_intDy );

  MoveSizeLeft( IDC_0F_BUTTON_HELP, l_intDx );
  MoveSizeWidth( IDC_0F_COMBO_HKEY, l_intDx );
  MoveSizeWidth( IDC_0F_EDIT_VALUE, l_intDx );
  MoveSizeWidth( IDC_0F_EDIT_CONFIGURATION, l_intDx );
  MoveSizeWidth( IDC_0F_EDIT_PREVIEW, l_intDx );
  MoveSizeTopWidth( IDC_0F_STATIC_SEPARATOR, l_intDy, l_intDx );
  MoveSizePos( IDOK, l_intDx, l_intDy );
  MoveSizePos( IDCANCEL, l_intDx, l_intDy );
  MoveSizeTop( IDC_0F_BUTTON_EXPORT, l_intDy );
  MoveSizeTop( IDC_0F_BUTTON_IMPORT, l_intDy );

  InvalidateAllControls();

}

