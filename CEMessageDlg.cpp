// Document modified at : Sunday, January 24, 2010 4:03:06 AM , by user : Pavel Sokolov , from computer : CREA7OR
// CEMessageDlg.cpp : implementation file
//
#include "stdafx.h"
#include "CEMessageDlg.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

#define THIS_WND	0x0B

DWORD gControls00B[] =
{
  0x0B00, IDC_0B_STATIC,
  0x0200, IDOK,
  0
};


DWORD gToolTips00B[] =
{
  0xA000, IDC_0B_BUTTON_HELP,
  0
};


CEMessageDlg::CEMessageDlg( LPMESSAGE lp_ceMessage, CWnd* pParent /*=NULL*/ ) : CEResizeDialog( CEMessageDlg::IDD, pParent )
{
  SetWindowSettingsStructure( &Core()->GetWindowsSet()->m_stMessageEditor );
  mp_dwordToolTips = gToolTips00B;
  //{{AFX_DATA_INIT(CEMessageDlg)
    // NOTE: the ClassWizard will add member initialization here
  //}}AFX_DATA_INIT
  mp_ceMessage = lp_ceMessage;
}


void CEMessageDlg::DoDataExchange( CDataExchange* pDX )
{
  CEResizeDialog::DoDataExchange( pDX );
  //{{AFX_DATA_MAP(CEMessageDlg)
  DDX_Control( pDX, IDC_0B_BUTTON_HELP, m_ctrlButtonHelp0B );
  DDX_Control( pDX, IDC_0B_STATIC_TIME, m_ctrlStaticTime );
  DDX_Control( pDX, IDC_0B_TEXT, m_ctrlStaticText );
  DDX_Control( pDX, IDC_0B_ICON, m_ctrlStaticIcon );
  //}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP( CEMessageDlg, CEResizeDialog )
  //{{AFX_MSG_MAP(CEMessageDlg)
  ON_BN_CLICKED( IDC_0B_BUTTON_HELP, OnButtonHelp )
  //}}AFX_MSG_MAP
END_MESSAGE_MAP()

BOOL CEMessageDlg::OnInitDialog()
{
  CEResizeDialog::OnInitDialog();

  Core()->GetLanguage()->OnInitWindow( this, gControls00B );

  UINT l_uintIconIndex;
  switch ( mp_ceMessage->GetIcon())
  {
    case MICON_QUESTION:
      l_uintIconIndex = IDI_ICON_QUESTION_BIG;
      break;
    case MICON_WARNING:
      l_uintIconIndex = IDI_ICON_WARNING_BIG;
      break;
    case MICON_ERROR:
      l_uintIconIndex = IDI_ICON_ERROR_BIG;
      break;
    default:
      l_uintIconIndex = IDI_ICON_INFO_BIG;
      break;
  };
  HICON l_hiconIcon = AfxGetApp()->LoadIcon( l_uintIconIndex );
  m_ctrlStaticIcon.SetIcon( l_hiconIcon );
  m_ctrlStaticText.SetWindowText( mp_ceMessage->GetDescription());
  m_ctrlStaticTime.SetWindowText( mp_ceMessage->GetAlias());


  m_ctrlButtonHelp0B.SetIcon( IDI_ICON_HELP_SMALL );

  return TRUE;
}

void CEMessageDlg::OnButtonHelp()
{
  ShellExecute( GetDesktopWindow()->m_hWnd, _T( "open" ), _T( "HH.EXE" ), _T( "ms-its:backuptime.chm::/html/view-message.html" ), NULL, SW_SHOWDEFAULT );
}

void CEMessageDlg::ReCalculateLayout()
{
  int l_intDx, l_intDy;
  GetNewOffset( l_intDx, l_intDy );

  MoveSizeTopWidth( IDC_0B_STATIC_SEPARATOR, l_intDy, l_intDx );
  MoveSizeLeft( IDC_0B_BUTTON_HELP, l_intDx );
  MoveSizePos( IDOK, l_intDx, l_intDy );
  MoveSizeSize( IDC_0B_TEXT, l_intDx, l_intDy );

  InvalidateAllControls();

}
