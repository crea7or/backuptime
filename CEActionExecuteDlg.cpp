// Document modified at : Sunday, January 24, 2010 4:00:07 AM , by user : Pavel Sokolov , from computer : CREA7OR
// CEActionExecuteDlg.cpp : implementation file
#include "stdafx.h"
#include "CEActionExecuteDlg.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

#define THIS_WND	0x14

DWORD gControls014[] =
{
  0x1400, IDC_14_STATIC_00,
  0x0200, IDOK,
  0x0201, IDCANCEL,
  0x020A, IDC_14_BUTTON_BROWSE,
  0x1401, IDC_14_STATIC_01,
  0
};

DWORD gToolTips014[] =
{
  0xA000, IDC_14_BUTTON_HELP,
  0
};

CEActionExecuteDlg::CEActionExecuteDlg( LPACTIONEXECUTE lp_ceAction, CWnd* pParent /*=NULL*/ ) : CEActionDialog( CLEAN_USE, lp_ceAction, CEActionExecuteDlg::IDD, pParent )
{
  mp_dwordToolTips = gToolTips014;
  //{{AFX_DATA_INIT(CEActionExecuteDlg)
  //}}AFX_DATA_INIT
  mp_ceAction = lp_ceAction;
  m_csArguments = mp_ceAction->GetArguments();
}


void CEActionExecuteDlg::DoDataExchange( CDataExchange* pDX )
{
  CEActionDialog::DoDataExchange( pDX );
  //{{AFX_DATA_MAP(CEActionExecuteDlg)
  DDX_Control( pDX, IDC_14_BUTTON_HELP, m_ctrlButtonHelp14 );
  DDX_Text( pDX, IDC_14_EDIT_ARGUMENTS, m_csArguments );
  DDV_MaxChars( pDX, m_csArguments, 256 );
  //}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP( CEActionExecuteDlg, CEActionDialog )
  //{{AFX_MSG_MAP(CEActionExecuteDlg)
  ON_BN_CLICKED( IDC_14_BUTTON_BROWSE, Browse )
  ON_BN_CLICKED( IDC_14_BUTTON_HELP, OnButtonHelp )
  //}}AFX_MSG_MAP
END_MESSAGE_MAP()

void CEActionExecuteDlg::OnOK()
{
  if ( CheckAndSaveAlias())
  {
    mp_ceAction->SetArguments( m_csArguments );
    CEActionDialog::OnOK();
  }
}

void CEActionExecuteDlg::Browse()
{
  CString l_csExec;
  if ( CEFile::PickTheFile( this, &l_csExec, _T( "All files\0*.*\0" )))
  {
    m_csInfo = l_csExec;
    SetDlgItemText( IDC_EDIT_INFO, m_csInfo );
  }
}

BOOL CEActionExecuteDlg::OnInitDialog()
{
  CEActionDialog::OnInitDialog();

  Core()->GetLanguage()->OnInitWindow( this, gControls014 );

  m_ctrlButtonHelp14.SetIcon( IDI_ICON_HELP_SMALL );

  return TRUE;
}

void CEActionExecuteDlg::OnButtonHelp()
{
  ShellExecute( GetDesktopWindow()->m_hWnd, _T( "open" ), _T( "HH.EXE" ), _T( "ms-its:backuptime.chm::/html/action-execute.html" ), NULL, SW_SHOWDEFAULT );
}
