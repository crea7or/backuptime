// Document modified at : Sunday, May 16, 2010 2:42:26 AM , by user : Pavel Sokolov , from computer : CREA7OR
// AboutDlg.cpp : implementation file
#include "stdafx.h"
#include "Resource.h"
#include "AboutDlg.h"
#include "AutoBuildCount.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

#define THIS_WND	0x04

DWORD gControls004[]=
{ 
	0x0400, IDC_04_STATIC_00,
	0x0200, IDOK,
	0x0401, IDC_04_STATIC_01,
	0x0402, IDC_04_STATIC_02,
	0x0403, IDC_04_STATIC_03,
	0x0404, IDC_04_STATIC_PURCHASE,
	0x0405, IDC_04_STATIC_05,
	0
};

DWORD gToolTips004[]=
{ 
	0xA000, IDC_04_BUTTON_HELP,
	0xA001, IDC_04_STATIC_WEB,
	0xA001, IDC_04_STATIC_INFO,
	0xA002, IDC_04_STATIC_EMAIL,
	0xA003, IDC_04_STATIC_REGINFO,
	0
};

CAboutDlg::CAboutDlg() : CEDialog(CAboutDlg::IDD)
{
	//{{AFX_DATA_INIT(CAboutDlg)
	//}}AFX_DATA_INIT
	mp_dwordToolTips = gToolTips004;
}

void CAboutDlg::DoDataExchange(CDataExchange* pDX)
{
	CEDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CAboutDlg)
	DDX_Control(pDX, IDC_04_BUTTON_HELP, m_ctrlButtonHelp04);
	//}}AFX_DATA_MAP
	DDX_Control( pDX, IDC_04_STATIC_WEB , m_ctrlWebPage );
	DDX_Control( pDX, IDC_04_STATIC_EMAIL , m_ctrlSupportEmail );
	DDX_Control( pDX, IDC_04_STATIC_PURCHASE , m_ctrlPurchasePage );
	DDX_Control( pDX, IDC_04_STATIC_INFO , m_ctrlInfoPage );
}

BEGIN_MESSAGE_MAP(CAboutDlg, CEDialog)
	//{{AFX_MSG_MAP(CAboutDlg)
	ON_BN_CLICKED(IDC_04_BUTTON_HELP, OnButtonHelp)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

BOOL CAboutDlg::OnInitDialog() 
{
	CEDialog::OnInitDialog();
	
//	#ifdef VERSION_ENG
	Core()->GetLanguage()->OnInitWindow( this, gControls004 );
//	#endif

	SetDlgItemText( IDC_04_STATIC_WEB , BACKUPTIME_URL_CORP);
	SetDlgItemText( IDC_04_STATIC_INFO , BACKUPTIME_URL_WEB );
	SetDlgItemText( IDC_04_STATIC_EMAIL , BACKUPTIME_URL_EMAIL );

	m_ctrlWebPage.SetURL( BACKUPTIME_ABT_CORP_PAGE );
	m_ctrlWebPage.SetLinkCursor( LoadCursor( AfxGetInstanceHandle(), MAKEINTRESOURCE( IDC_CURSOR_HAND )));

	m_ctrlPurchasePage.SetURL( BACKUPTIME_ABT_REG_PAGE );
	m_ctrlPurchasePage.SetLinkCursor( LoadCursor( AfxGetInstanceHandle(), MAKEINTRESOURCE( IDC_CURSOR_HAND )));

	m_ctrlInfoPage.SetURL( BACKUPTIME_ABT_INFO_PAGE );
	m_ctrlInfoPage.SetLinkCursor( LoadCursor( AfxGetInstanceHandle(), MAKEINTRESOURCE( IDC_CURSOR_HAND )));

	CString l_csSubj;
	l_csSubj.Format( BACKUPTIME_SUPPORT, BACKUPTIME );
	m_ctrlSupportEmail.SetURL( l_csSubj );
	m_ctrlSupportEmail.SetLinkCursor( LoadCursor( AfxGetInstanceHandle(), MAKEINTRESOURCE( IDC_CURSOR_HAND )));

	CString l_csTemp, l_csText;
	Core()->GetLanguage()->GetString( 0x00, 0x12, &l_csTemp );
	l_csText.Format( l_csTemp, BUILDCOUNT_NUM  );
	SetDlgItemText( IDC_04_STATIC_BUILD , l_csText );
	SetDlgItemText( IDC_04_STATIC_VERSION , BACKUPTIME );

	m_ctrlButtonHelp04.SetIcon( IDI_ICON_HELP_SMALL ); 

	if ( Core()->GetRunTimeSet()->m_dwordRegNumber != 0 )
	{
		SetDlgItemText( IDC_04_STATIC_REGINFO, Core()->GetRunTimeSet()->m_csRegInfo );
		EnableControl( FALSE, IDC_04_STATIC_PURCHASE );
	}
	else
	{
//		if ( Core()->GetRunTimeSet()->m_intLeft > 0 )
//		{
			Core()->GetLanguage()->GetString( 0x00, 0x1F, &l_csTemp );
			l_csText.Format( l_csTemp, Core()->GetRunTimeSet()->m_intLeft );

			l_csTemp = l_csText.Left( l_csText.Find( _T(".") ));

			SetDlgItemText( IDC_04_STATIC_REGINFO, l_csTemp );
//		}
//		else
//		{
//			Core()->GetLanguage()->GetString( 0x00, 0x2A, &l_csTemp );
//			SetDlgItemText( IDC_04_STATIC_REGINFO, l_csTemp );
//		}
	}

	return TRUE;
}

void CAboutDlg::OnButtonHelp() 
{
	ShellExecute(GetDesktopWindow()->m_hWnd, _T("open"), _T("HH.EXE"), _T("ms-its:backuptime.chm::/html/about.html"), NULL,SW_SHOWDEFAULT );
}
