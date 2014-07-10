// Document modified at : Sunday, January 24, 2010 4:03:05 AM , by user : Pavel Sokolov , from computer : CREA7OR
// CEActionSendMessageDlg.cpp : implementation file
#include "stdafx.h"
#include "CEActionSendMessageDlg.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

#define THIS_WND	0x13

DWORD gControls013[]=
{ 
	0x1300, IDC_13_STATIC_00,
	0x0200, IDOK,
	0x0201, IDCANCEL,
	0x0202, IDC_13_STATIC_02,
	0x0203, IDC_13_STATIC_03,
	0x1301, IDC_13_STATIC_01,
	0
};

DWORD gToolTips013[]=
{ 
	0xA000, IDC_13_BUTTON_HELP,
	0
};

CEActionSendMessageDlg::CEActionSendMessageDlg( LPACTIONSENDMESSAGE lp_ceAction , CWnd* pParent /*=NULL*/) : CEActionDialog( CLEAN_USE, lp_ceAction , CEActionSendMessageDlg::IDD, pParent)
{
	mp_dwordToolTips = gToolTips013;
	//{{AFX_DATA_INIT(CEActionSendMessageDlg)
	//}}AFX_DATA_INIT
	mp_ceActionSendMessage = lp_ceAction;
	m_csText = mp_ceActionSendMessage->GetText();
}


void CEActionSendMessageDlg::DoDataExchange(CDataExchange* pDX)
{
	CEActionDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CEActionSendMessageDlg)
	DDX_Control(pDX, IDC_13_BUTTON_HELP, m_ctrlButtonHelp13);
	DDX_Text(pDX, IDC_13_EDIT_TEXT, m_csText);
	DDV_MaxChars(pDX, m_csText, 420);
	//}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(CEActionSendMessageDlg, CEActionDialog)
	//{{AFX_MSG_MAP(CEActionSendMessageDlg)
	ON_BN_CLICKED(IDC_13_BUTTON_HELP, OnButtonHelp)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

void CEActionSendMessageDlg::OnOK() 
{
	if ( CheckAndSaveAlias())
	{
		mp_ceActionSendMessage->SetText( m_csText );	
		CEActionDialog ::OnOK();
	}
}

BOOL CEActionSendMessageDlg::OnInitDialog() 
{
	CEActionDialog::OnInitDialog();

	Core()->GetLanguage()->OnInitWindow( this, gControls013 );
	
	m_ctrlButtonHelp13.SetIcon( IDI_ICON_HELP_SMALL );

	return TRUE;
}

void CEActionSendMessageDlg::OnButtonHelp() 
{
	ShellExecute(GetDesktopWindow()->m_hWnd, _T("open"), _T("HH.EXE"), _T("ms-its:backuptime.chm::/html/action-send-message.html"), NULL,SW_SHOWDEFAULT );
}
