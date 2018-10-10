// Document modified at : Monday, May 03, 2010 5:38:35 AM , by user : Pavel Sokolov , from computer : CREA7OR
// CESettingsDlg.cpp : implementation file
#include "stdafx.h"
#include "CESettingsDlg.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

#define THIS_WND	0x0C

DWORD gControls00C[] =
{
  0x0C00, IDC_0C_CHECK_STARTUP,
  0x0200, IDOK,
  0x0201, IDCANCEL,
  0x0C01, IDC_0C_CHECK_SYSTEM_TRAY,
  0x0C02, IDC_0C_CHECK_RUN_MINIMISED,
  0x0C03, IDC_0C_CHECK_ASK_FOR_EXIT,
  0x0C04, IDC_0C_CHECK_SHOW_GRID,
  0x0C05, IDC_0C_STATIC_LANGUAGE,
  0x0C06, IDC_0C_CHECK_FOLDERS_SIZE,
  0x0C07, IDC_0C_STATIC_LOG_SIZE,
  0x0C08, IDC_0C_BEEP_ON_ERROR,
  0x0C09, IDC_0C_BEEP_ON_SPEAKER,
  //	0x0C0A, IDC_0C_SYSTEM_COPY,
    0x0C0B, IDC_0C_CHECK_UPDATES,
    0
};

DWORD gToolTips00C[] =
{
  0xA000, IDC_0C_BUTTON_HELP,
  0
};

CESettingsDlg::CESettingsDlg( CWnd* pParent /*=NULL*/ ) : CEDialog( CESettingsDlg::IDD, pParent )
{
  mp_dwordToolTips = gToolTips00C;
  //{{AFX_DATA_INIT(CESettingsDlg)
  //}}AFX_DATA_INIT
  m_boolCheckFoldersSize = Core()->GetSystemSet()->m_boolCheckFoldersSize;
  m_boolRunMinimised = Core()->GetInterfaceSet()->m_boolRunMinimised;
  m_boolListCtrlGrid = Core()->GetInterfaceSet()->m_boolListCtrlGrid;
  m_boolStartUp = Core()->GetInterfaceSet()->m_boolStartUp;
  m_boolSystemTray = Core()->GetInterfaceSet()->m_boolSystemTray;
  m_intEntriesInTheLog = Core()->GetSystemSet()->m_intEntriesInTheLog;
  m_boolAskForExit = Core()->GetInterfaceSet()->m_boolAskForExit;
  m_boolBeepOnError = Core()->GetSystemSet()->m_boolBeepOnError;
  m_boolBeepOnSpeaker = Core()->GetSystemSet()->m_boolBeepOnSpeaker;
  m_boolCheckForUpdates = Core()->GetInterfaceSet()->m_boolCheckForUpdates;
}


void CESettingsDlg::DoDataExchange( CDataExchange* pDX )
{
  CEDialog::DoDataExchange( pDX );
  //{{AFX_DATA_MAP(CESettingsDlg)
  DDX_Control( pDX, IDC_0C_BEEP_ON_ERROR, m_ctrlBeepCheckbox );
  DDX_Control( pDX, IDC_0C_BUTTON_HELP, m_ctrlButtonHelp0C );
  DDX_Control( pDX, IDC_0C_COMBO_LANGUAGE, m_mfcLanguageCtrl );
  DDX_Check( pDX, IDC_0C_CHECK_FOLDERS_SIZE, m_boolCheckFoldersSize );
  DDX_Check( pDX, IDC_0C_CHECK_RUN_MINIMISED, m_boolRunMinimised );
  DDX_Check( pDX, IDC_0C_CHECK_SHOW_GRID, m_boolListCtrlGrid );
  DDX_Check( pDX, IDC_0C_CHECK_STARTUP, m_boolStartUp );
  DDX_Check( pDX, IDC_0C_CHECK_SYSTEM_TRAY, m_boolSystemTray );
  DDX_Text( pDX, IDC_0C_EDIT_LOG_SIZE, m_intEntriesInTheLog );
  DDV_MinMaxInt( pDX, m_intEntriesInTheLog, 1, 1048900 );
  DDX_Check( pDX, IDC_0C_CHECK_ASK_FOR_EXIT, m_boolAskForExit );
  DDX_Check( pDX, IDC_0C_BEEP_ON_ERROR, m_boolBeepOnError );
  DDX_Check( pDX, IDC_0C_BEEP_ON_SPEAKER, m_boolBeepOnSpeaker );

  DDX_Check( pDX, IDC_0C_CHECK_UPDATES, m_boolCheckForUpdates );
  //}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP( CESettingsDlg, CEDialog )
  //{{AFX_MSG_MAP(CESettingsDlg)
  ON_CBN_SELENDOK( IDC_0C_COMBO_LANGUAGE, SelectLanguage )
  ON_BN_CLICKED( IDC_0C_BUTTON_HELP, OnButtonHelp )
  //}}AFX_MSG_MAP
END_MESSAGE_MAP()


BOOL CESettingsDlg::OnInitDialog()
{
  CEDialog::OnInitDialog();

  Core()->GetLanguage()->OnInitWindow( this, gControls00C );

  CStringArray l_csaLanguages;
  Core()->GetLanguage()->GetNames( &l_csaLanguages );
  CEHelper::ArrayToCombo( &m_mfcLanguageCtrl, &l_csaLanguages );
  m_mfcLanguageCtrl.SelectString( -1, Core()->GetInterfaceSet()->m_csLanguage );

  m_ctrlBeepCheckbox.AddControlToList( IDC_0C_BEEP_ON_SPEAKER );
  m_ctrlBeepCheckbox.SetCheck( m_boolBeepOnError );

  m_ctrlButtonHelp0C.SetIcon( IDI_ICON_HELP_SMALL );

  return TRUE;
}

void CESettingsDlg::OnOK()
{
  UpdateData( TRUE );

  Core()->GetSystemSet()->m_boolCheckFoldersSize = m_boolCheckFoldersSize;
  Core()->GetInterfaceSet()->m_boolRunMinimised = m_boolRunMinimised;
  Core()->GetInterfaceSet()->m_boolListCtrlGrid = m_boolListCtrlGrid;
  Core()->GetInterfaceSet()->m_boolStartUp = m_boolStartUp;
  Core()->GetInterfaceSet()->m_boolSystemTray = m_boolSystemTray;
  Core()->GetSystemSet()->m_intEntriesInTheLog = m_intEntriesInTheLog;
  Core()->GetInterfaceSet()->m_boolAskForExit = m_boolAskForExit;
  Core()->GetSystemSet()->m_boolBeepOnError = m_boolBeepOnError;
  Core()->GetSystemSet()->m_boolBeepOnSpeaker = m_boolBeepOnSpeaker;
  Core()->GetInterfaceSet()->m_boolCheckForUpdates = m_boolCheckForUpdates;

  CEDialog::OnOK();
}

void CESettingsDlg::SelectLanguage()
{
  CString l_csString;
  int l_intCnt = m_mfcLanguageCtrl.GetCurSel();
  m_mfcLanguageCtrl.GetLBText( l_intCnt, l_csString );
  if ( l_csString.Compare( Core()->GetInterfaceSet()->m_csLanguage ) != 0 )
  {
    if ( Core()->GetLanguage()->ActivateLanguage( l_csString ))
    {
      Core()->GetInterfaceSet()->m_csLanguage = l_csString;
      Core()->GetLanguage()->PrintActiveLanguage();
    }
    else
    {
      Core()->GetLanguage()->ActivateLanguage( Core()->GetInterfaceSet()->m_csLanguage );
      Core()->GetLanguage()->Warning( 0x13 );
    }
  }
}

void CESettingsDlg::OnButtonHelp()
{
  ShellExecute( GetDesktopWindow()->m_hWnd, _T( "open" ), _T( "HH.EXE" ), _T( "ms-its:backuptime.chm::/html/settings.html" ), NULL, SW_SHOWDEFAULT );
}
