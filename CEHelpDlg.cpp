// Document modified at : Friday, July 26, 2002 11:50:56 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CEHelpDlg.cpp : implementation file
#include "stdafx.h"
#include "CEHelpDlg.h"
#include "Resource.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

CEHelpDlg::CEHelpDlg( CWnd* pParent /*=NULL*/ ) : CEDialog( CEHelpDlg::IDD, pParent )
{
	//{{AFX_DATA_INIT( CEHelpDlg )
		// NOTE: the ClassWizard will add member initialization here
	//}}AFX_DATA_INIT
}

void CEHelpDlg::DoDataExchange( CDataExchange* pDX )
{
	CEDialog::DoDataExchange( pDX );
	//{{AFX_DATA_MAP( CEHelpDlg )
	DDX_Control( pDX, IDOK, m_ctrlButtonClose );
	//}}AFX_DATA_MAP
}

BEGIN_MESSAGE_MAP( CEHelpDlg, CEDialog )
	//{{AFX_MSG_MAP( CEHelpDlg )
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

void CEHelpDlg::OnOK() 
{

	
	CEDialog::OnOK();
}

BOOL CEHelpDlg::OnInitDialog() 
{
	CEDialog ::OnInitDialog();
	
//	m_ctrlButtonClose.SetIcon( IDI_ICON_CLOSE_SMALL ); 
	
	return TRUE;
}

void CEHelpDlg::OnCancel() 
{
	// TODO: Add extra cleanup here
	
	CEDialog ::OnCancel();
}
