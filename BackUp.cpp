// Document modified at : Saturday, May 15, 2010 11:13:02 PM , by user : Pavel Sokolov , from computer : CREA7OR
// BackUp.cpp : Defines the class behaviors for the application.
#include "stdafx.h"
#include "BackUp.h"
#include "BackUpDlg.h"
#include "AboutDlg.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

BEGIN_MESSAGE_MAP(CBackUpApp, CWinApp)
	//{{AFX_MSG_MAP(CBackUpApp)
		// NOTE - the ClassWizard will add and remove mapping macros here.
		//    DO NOT EDIT what you see in these blocks of generated code!
	//}}AFX_MSG
	ON_COMMAND(ID_HELP, CWinApp::OnHelp)
END_MESSAGE_MAP()

CBackUpApp::CBackUpApp()
{
}

CBackUpApp theApp;

BOOL CBackUpApp::InitInstance()
{
//	InitCommonControls();    // initialize common control library

	CWinApp::InitInstance(); // call parent class method

#ifdef _AFXDLL
	Enable3dControls();			// Call this when using MFC in a shared DLL
#else
	Enable3dControlsStatic();	// Call this when linking to MFC statically
#endif
	
	HANDLE l_hQuit = CreateMutex( NULL , TRUE , _T("CEZEO software BackUpTime Application"));
	if ( ::GetLastError() != ERROR_ALREADY_EXISTS )
	{



		// Change App Name! ###
		TCHAR l_charNewAppName[] = _T("BackUpTime");
		LPCTSTR lp_charNameApp = m_pszAppName;
		m_pszAppName = l_charNewAppName;
		// End Change App Name ###

		SetRegistryKey( _T( "CEZEO software" ));

		TCHAR l_strPath[MAX_PATH];
		TCHAR l_strDir[MAX_PATH];
		_tsplitpath( m_pszHelpFilePath, l_strPath , l_strDir, NULL, NULL );
		_tcscat( l_strPath , l_strDir );
		SetCurrentDirectory( l_strPath );
	
		CoInitialize( NULL );

		if ( AfxInitRichEditEx())
		{
			// Create core component
			NewCore();

			if ( Core()->Start())
			{
	

//				if ( Core()->GetRunTimeSet()->m_dwordRegNumber == 0 )
//				{
//					CAboutDlg dlgAbout;
//					dlgAbout.DoModal();
//				}
				
//				if (( Core()->GetRunTimeSet()->m_dwordRegNumber > 0 ) || ( Core()->GetRunTimeSet()->m_intLeft > 0 ))
//				{
					try
					{
						CBackUpDlg dlg;
						m_pMainWnd = &dlg;
						dlg.DoModal();
						Core()->SaveSettings();
					}
					catch( ... )
					{
						AfxMessageBox(_T("Internal error"));
					}
//				}
			}
			else
			{
				AfxMessageBox(_T("Core Initialization failed"));
			}
			// Delete core component		
			DeleteCore();
		}
		else
		{
			AfxMessageBox(_T("Can't init RichEdit control"));
		}

		// Restore App Name ! ###
		m_pszAppName = lp_charNameApp;
		// End Restore App Name ! ###
		
		ReleaseMutex( l_hQuit );
		CloseHandle( l_hQuit );
	}
	return FALSE;
}
