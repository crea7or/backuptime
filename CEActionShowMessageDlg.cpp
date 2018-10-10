// Document modified at : Sunday, January 24, 2010 4:03:05 AM , by user : Pavel Sokolov , from computer : CREA7OR
// CEActionShowMessageDlg.cpp : implementation file
#include "stdafx.h"
#include "CEActionShowMessageDlg.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

#define THIS_WND	0x11

DWORD gControls011[] =
{
  0x1100, IDC_11_STATIC_00,
  0x0200, IDOK,
  0x0201, IDCANCEL,
  0x0202, IDC_11_STATIC_01,
  0x0203, IDC_11_STATIC_02,
  0
};

DWORD gToolTips011[] =
{
  0xA000, IDC_11_BUTTON_HELP,
  0
};

CEActionShowMessageDlg::CEActionShowMessageDlg( LPACTIONSHOWMESSAGE lp_ceAction, CWnd* pParent /*=NULL*/ ) : CEActionDialog( CLEAN_USE, lp_ceAction, CEActionShowMessageDlg::IDD, pParent )
{
  mp_dwordToolTips = gToolTips011;
  //{{AFX_DATA_INIT( CEActionShowMessageDlg )
  //}}AFX_DATA_INIT
  mp_ceAction = lp_ceAction;
}


void CEActionShowMessageDlg::DoDataExchange( CDataExchange* pDX )
{
  CEActionDialog::DoDataExchange( pDX );
  //{{AFX_DATA_MAP( CEActionShowMessageDlg )
  DDX_Control( pDX, IDC_11_BUTTON_HELP, m_ctrlButtonHelp11 );
  //}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP( CEActionShowMessageDlg, CEActionDialog )
  //{{AFX_MSG_MAP( CEActionShowMessageDlg )
  ON_BN_CLICKED( IDC_11_BUTTON_HELP, OnButtonHelp )
  //}}AFX_MSG_MAP
END_MESSAGE_MAP()

void CEActionShowMessageDlg::OnOK()
{
  if ( CheckAndSaveAlias())
  {
    CEActionDialog::OnOK();
  }
}

BOOL CEActionShowMessageDlg::OnInitDialog()
{
  CEActionDialog::OnInitDialog();

  Core()->GetLanguage()->OnInitWindow( this, gControls011 );

  m_ctrlButtonHelp11.SetIcon( IDI_ICON_HELP_SMALL );

  return TRUE;
}

void CEActionShowMessageDlg::OnButtonHelp()
{
  ShellExecute( GetDesktopWindow()->m_hWnd, _T( "open" ), _T( "HH.EXE" ), _T( "ms-its:backuptime.chm::/html/action-show-message.html" ), NULL, SW_SHOWDEFAULT );
}
