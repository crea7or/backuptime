// Document modified at : Sunday, January 24, 2010 4:10:59 AM , by user : Pavel Sokolov , from computer : CREA7OR
// CEDialog.cpp : implementation file
#include "stdafx.h"
#include "CEDialog.h"
#include "AboutDlg.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

CEDialog::CEDialog( UINT l_uintDlgID, CWnd* pParent /*=NULL*/ )	: CDialog(  l_uintDlgID, pParent )
{
	m_boolMainWindow = FALSE;
	//{{AFX_DATA_INIT( CEDialog )
		// NOTE: the ClassWizard will add member initialization here
	//}}AFX_DATA_INIT
	m_boolHiddenWindow = FALSE;
	m_boolSystemTray = FALSE;
	m_boolAllowResize = FALSE;
	mp_dwordToolTips = NULL;
}

void CEDialog::DoDataExchange( CDataExchange* pDX )
{
	CDialog::DoDataExchange( pDX );
	//{{AFX_DATA_MAP( CEDialog )
		// NOTE: the ClassWizard will add DDX and DDV calls here
	//}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP( CEDialog, CDialog )
	//{{AFX_MSG_MAP( CEDialog )
	ON_WM_GETMINMAXINFO()
	ON_WM_SYSCOMMAND()
	ON_WM_QUERYDRAGICON()
	ON_MESSAGE( MSG_NOTIFYICON , TrayIconNotify ) 	 //message mapped to function
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()


/*
void CEDialog::OnWindowPosChanging( WINDOWPOS *lpwndpos) 
{
    if( m_boolFirstTimeShow == TRUE && Core()->GetInterfaceSet()->m_boolRunMinimised == TRUE )
	{
       lpwndpos->flags &= ~SWP_SHOWWINDOW;
	}
    CDialog::OnWindowPosChanging(lpwndpos);
    if( m_boolFirstTimeShow == TRUE && Core()->GetInterfaceSet()->m_boolRunMinimised == TRUE )
	{
       lpwndpos->flags &= ~SWP_SHOWWINDOW;
	   m_boolFirstTimeShow = FALSE;
	}
}*/

int CEDialog::DoModal()
{
	// can be constructed with a resource template or InitModalIndirect
	ASSERT( m_lpszTemplateName != NULL || m_hDialogTemplate != NULL || m_lpDialogTemplate != NULL );
	// load resource as necessary
	LPCDLGTEMPLATE lpDialogTemplate = m_lpDialogTemplate;
	HGLOBAL hDialogTemplate = m_hDialogTemplate;
	HINSTANCE hInst = AfxGetResourceHandle();
	if ( m_lpszTemplateName != NULL )
	{
		hInst = AfxFindResourceHandle( m_lpszTemplateName, RT_DIALOG );
		HRSRC hResource = ::FindResource( hInst, m_lpszTemplateName, RT_DIALOG );
		hDialogTemplate = LoadResource( hInst, hResource );
	}
	if ( hDialogTemplate != NULL )
	{
		lpDialogTemplate = ( LPCDLGTEMPLATE )LockResource( hDialogTemplate );
	}
	// return -1 in case of failure to load the dialog template resource
	if ( lpDialogTemplate == NULL )
	{
		return -1;
	}
	// disable parent ( before creating dialog )
	HWND hWndParent = PreModal();
	AfxUnhookWindowCreate();
	BOOL bEnableParent = FALSE;
	if ( hWndParent != NULL && ::IsWindowEnabled( hWndParent ))
	{
		::EnableWindow( hWndParent, FALSE );
		bEnableParent = TRUE;
	}
	TRY
	{
		// create modeless dialog
		AfxHookWindowCreate( this );
		if ( CreateDlgIndirect( lpDialogTemplate,	CWnd::FromHandle( hWndParent ), hInst ))
		{
			if ( m_nFlags & WF_CONTINUEMODAL )
			{
				// enter modal loop
				//DWORD dwFlags = MLF_SHOWONIDLE;
				DWORD dwFlags = 0;
				if ( GetStyle() & DS_NOIDLEMSG )
				{
					dwFlags |= MLF_NOIDLEMSG;
				}
				VERIFY( RunModalLoop( dwFlags ) == m_nModalResult );
			}

			// hide the window before enabling the parent, etc.
			if ( m_hWnd != NULL )
			{
				SetWindowPos( NULL, 0, 0, 0, 0, SWP_HIDEWINDOW|	SWP_NOSIZE|SWP_NOMOVE|SWP_NOACTIVATE|SWP_NOZORDER );
			}
		}
	}
	CATCH_ALL( e )
	{
		e->Delete(); // DELETE_EXCEPTION( e );
		m_nModalResult = -1;
	}
	END_CATCH_ALL

	if ( bEnableParent )
	{
		::EnableWindow( hWndParent, TRUE );
	}
	if ( hWndParent != NULL && ::GetActiveWindow() == m_hWnd )
	{
		::SetActiveWindow( hWndParent );
	}

	// destroy modal window
	DestroyWindow();
	PostModal();

	// unlock/free resources as necessary
	if ( m_lpszTemplateName != NULL || m_hDialogTemplate != NULL )
	{
		UnlockResource( hDialogTemplate );
	}
	if ( m_lpszTemplateName != NULL )
	{
		FreeResource( hDialogTemplate );
	}
	return m_nModalResult;
}

void CEDialog::EnableControl( const BOOL l_boolEnable, const UINT l_uintCtrlID )
{
	GetDlgItem( l_uintCtrlID )->EnableWindow( l_boolEnable );
}
/*
void CEDialog::EnableControls( BOOL l_boolEnable, UINT l_uintCtrlID , ... )
{
   UINT l_uintID  = l_uintCtrlID;
   va_list l_vaMarker;
   va_start( l_vaMarker, l_uintCtrlID );     // Initialize variable arguments. 
   while( l_uintID != 0 )
   {
		EnableControl( l_boolEnable , l_uintID );
		l_uintID = va_arg( l_vaMarker, UINT );
   }
   va_end( l_vaMarker );              // Reset variable arguments.      
}

void CEDialog::ShowWindows( UINT l_uintCmd, CWnd* lp_mfcWnd , ... )
{
   CWnd* lp_mfcWindow  = lp_mfcWnd;
   va_list l_vaMarker;
   va_start( l_vaMarker, lp_mfcWnd );     // Initialize variable arguments. 
   while( lp_mfcWindow != NULL )
   {
		lp_mfcWindow->ShowWindow( l_uintCmd );
		lp_mfcWindow = va_arg( l_vaMarker, CWnd* );
   }
   va_end( l_vaMarker );              // Reset variable arguments.      
}
*/

BOOL CEDialog::OnInitDialog() 
{
	CDialog ::OnInitDialog();
	
	ASSERT(( IDM_ABOUTBOX & 0xFFF0 ) == IDM_ABOUTBOX );
	ASSERT( IDM_ABOUTBOX < 0xF000 );
	CMenu* pSysMenu = GetSystemMenu( FALSE );
	if ( pSysMenu != NULL )
	{
		CString l_csAboutMenu;
		Core()->GetLanguage()->GetString( 0x00, 0x01 , &l_csAboutMenu );
		if ( !l_csAboutMenu.IsEmpty())
		{
			pSysMenu->AppendMenu( MF_SEPARATOR );
			pSysMenu->AppendMenu( MF_STRING, IDM_ABOUTBOX, l_csAboutMenu );
		}
	}

	// Set the icon for this dialog.  The framework does this automatically
	//  when the application's main window is not a dialog
	SetIcon( Core()->GetMainIcon() , TRUE );			// Set big icon
	SetIcon( Core()->GetMainIcon() , FALSE );		// Set small icon

	EnableToolTips();

	if ( ! m_boolMainWindow )
	{
		CenterWindow( GetOwner());
	}
	SendMessage( DM_REPOSITION );

	return TRUE; 
}

void CEDialog::OnSysCommand( UINT nID, LPARAM lParam )
{
	if (( nID & 0xFFF0 ) == IDM_ABOUTBOX )
	{
		ShowAboutBox();
	}
	else
	{
		CDialog::OnSysCommand( nID, lParam );
		if ( nID == SC_MINIMIZE )   
		{
			WndMinimize();
		}
	}
}

void CEDialog::ShowAboutBox() 
{
		CAboutDlg dlgAbout;
		dlgAbout.DoModal();
}
// The system calls this to obtain the cursor to display while the user drags
//  the minimized window.
HCURSOR CEDialog::OnQueryDragIcon()
{
	return ( HCURSOR )  Core()->GetMainIcon();
}

void CEDialog::OnGetMinMaxInfo(MINMAXINFO *lpMMI)
{
    if ( ! m_boolAllowResize )
	{ 
       CDialog::OnGetMinMaxInfo(lpMMI); 
	} 
	else
	{
		lpMMI->ptMinTrackSize.y = m_intMinHeight;
		lpMMI->ptMinTrackSize.x = m_intMinWidth;
	}
}


void CEDialog::WndOnTop( const BOOL l_boolAction )
{
	if ( l_boolAction )
	{
		SetWindowPos( &wndTopMost, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_SHOWWINDOW );
	}
	else
	{
		SetWindowPos( &wndNoTopMost, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_SHOWWINDOW );
	}
}

void CEDialog::WndResetPosition() 
{
	SendMessage( DM_REPOSITION );
	WndShow();
}

void CEDialog::Tray( const DWORD l_dwordMsgType , const HICON hIconAtIndex, LPCTSTR lp_strToolTip )
{
	if (( l_dwordMsgType == NIM_DELETE ) && ( m_boolSystemTray == FALSE ))
	{
		return;
	}
	if (( l_dwordMsgType == NIM_ADD ) && ( m_boolSystemTray == TRUE ))
	{
		return;
	}
	if ( l_dwordMsgType == NIM_ADD )
	{
		m_boolSystemTray = TRUE;
	}
	if ( l_dwordMsgType == NIM_DELETE )
	{
		m_boolSystemTray = FALSE;
	}
	NOTIFYICONDATA l_stIconData;
	l_stIconData.cbSize = sizeof( NOTIFYICONDATA );
	l_stIconData.hWnd = GetSafeHwnd();
	l_stIconData.uID = 100 ;
	l_stIconData.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP;
	l_stIconData.uCallbackMessage = MSG_NOTIFYICON; 
	l_stIconData.hIcon = hIconAtIndex;	  
	lstrcpyn( l_stIconData.szTip, lp_strToolTip, _tcslen( lp_strToolTip ) + 1 );
	Shell_NotifyIcon( l_dwordMsgType, &l_stIconData );
}

LRESULT CEDialog::TrayIconNotify( WPARAM , LPARAM lParam )
{
	switch ( lParam )
	{
	case WM_LBUTTONDBLCLK:
		TrayLeftClick();
		break;
	case WM_RBUTTONDOWN:
		TrayRightClick();
		break;
//	case WM_LBUTTONDOWN:
//		TrayRightClick();
//		break;
	default:
		break;
	}
	return 0;
}

void CEDialog::WndMinimize()
{
	ShowWindow( SW_MINIMIZE );
	if ( Core()->GetInterfaceSet()->m_boolSystemTray )
	{
		ShowWindow( SW_HIDE );
	}
	m_boolHiddenWindow = TRUE;
}

void CEDialog::WndShow()
{
	if ( m_boolHiddenWindow )
	{
		ShowWindow( SW_SHOW );
		ShowWindow( SW_RESTORE );
		SendMessage( DM_REPOSITION );
	}
	else
	{
		WndOnTop( TRUE );
		WndOnTop( FALSE );
	}
	m_boolHiddenWindow = FALSE;
}

void CEDialog::TrayLeftClick()
{
	if ( ! IsOnScreen())
	{
		WndShow();
	}
	else
	{
		WndMinimize();
	}
}

void CEDialog::TrayRightClick()
{
	/*
	CMenu l_cMenu;
//	WndTrayMenuLoad( &l_cMenu );
	POINT l_xyPoint;
	GetCursorPos( &l_xyPoint );
	SetForegroundWindow();
	UpdateWindow();
	l_cMenu.TrackPopupMenu( TPM_LEFTALIGN | TPM_TOPALIGN, l_xyPoint.x, l_xyPoint.y, AfxGetMainWnd());
	*/
}

BOOL CEDialog::IsOnScreen()
{
	BOOL l_boolReturn = FALSE;
	WINDOWPLACEMENT l_stWnd;
	GetWindowPlacement( &l_stWnd );
	switch ( l_stWnd.showCmd )
	{
	case SW_SHOWMINIMIZED:
	case SW_SHOWMAXIMIZED:
		break;
	default:
		l_boolReturn = TRUE;
	}
	if ( m_boolHiddenWindow )
	{
		l_boolReturn = FALSE;
	}
	return l_boolReturn;
}

int CEDialog::OnToolHitTest( CPoint l_cpPoint, TOOLINFO*  lp_tiToolInfo ) const
{
    int l_iHit = CWnd::OnToolHitTest( l_cpPoint , lp_tiToolInfo );
    if ( lp_tiToolInfo != NULL && mp_dwordToolTips != NULL )
    {
		Core()->GetLanguage()->GetToolTip( mp_dwordToolTips , DWORD( l_iHit ), lp_tiToolInfo );
	}
    return l_iHit;
}

#if !defined( SPI_GETSCREENSAVERRUNNING )
#define SPI_GETSCREENSAVERRUNNING 114
#endif !defined( SPI_GETSCREENSAVERRUNNING )

BOOL CEDialog::IsScreenSaver()
{
   BOOL l_boolActive;  
   SystemParametersInfo( SPI_GETSCREENSAVERRUNNING, NULL,( LPVOID ) &l_boolActive, NULL ); 
   return l_boolActive;
}

void CEDialog::WinHelp(DWORD /*dwData*/, UINT /*nCmd*/) 
{
	// TODO: Add your specialized code here and/or call the base class
	OnButtonHelp();
	//	CDialog ::WinHelp(dwData, nCmd);
}
/*
void CEDialog::OnButtonHelp()
{
	HtmlHelp( GetDesktopWindow()->m_hWnd,"backuptime.chm::/html/index.html>default", HH_DISPLAY_TOPIC, NULL );
}*/
