// Document modified at : Thursday, April 20, 2017 3:41:51 AM , by user : Pavel , from computer : CREA7OR
// backup.cpp : Defines the class behaviors for the application.
#include "stdafx.h"
#include "backup.h"
#include "backup_dialog.h"
#include "about_dialog.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

BEGIN_MESSAGE_MAP( CBackUpApp, CWinApp )
  //{{AFX_MSG_MAP(CBackUpApp)
    // NOTE - the ClassWizard will add and remove mapping macros here.
    //    DO NOT EDIT what you see in these blocks of generated code!
  //}}AFX_MSG
  ON_COMMAND( ID_HELP, CWinApp::OnHelp )
END_MESSAGE_MAP()

CBackUpApp::CBackUpApp()
{}

CBackUpApp theApp;

BOOL CBackUpApp::InitInstance()
{
  CWinApp::InitInstance(); // call parent class method

  #ifndef VCNEW
  #ifdef _AFXDLL
  Enable3dControls();			// Call this when using MFC in a shared DLL
  #else
  Enable3dControlsStatic();	// Call this when linking to MFC statically
  #endif
  #endif

  HANDLE l_hQuit = CreateMutex( NULL, TRUE, L"CEZEO software BackUpTime Application" );
  if (::GetLastError() != ERROR_ALREADY_EXISTS)
  {
    // Change App Name! ###
    const wchar_t newAppName[] = L"BackUpTime";
    LPCWSTR oldNameApp = m_pszAppName;
    m_pszAppName = newAppName;
    // End Change App Name ###

    SetRegistryKey( L"CEZEO software" );

    wchar_t l_strPath[ MAX_PATH ];
    wchar_t l_strDir[ MAX_PATH ];
    _wsplitpath( m_pszHelpFilePath, l_strPath, l_strDir, NULL, NULL );
    wcscat( l_strPath, l_strDir );
    SetCurrentDirectory( l_strPath );

    HRESULT hr = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
    if (SUCCEEDED(hr) && AfxInitRichEditEx())
    {
      // Create core component
      NewCore();

      if ( Core()->Start())
      {
        try
        {
          CBackUpDlg dlg;
          m_pMainWnd = &dlg;
          dlg.DoModal();
          Core()->SaveSettings();
        }
        catch ( ... )
        {
          AfxMessageBox( L"Internal error" );
        }
      }
      else
      {
        AfxMessageBox( L"Core Initialization failed" );
      }
      // Delete core component
      DeleteCore();
    }
    else
    {
      AfxMessageBox( L"Can't init COM or RichEdit control" );
    }

    // Restore App Name ! ###
    m_pszAppName = oldNameApp;
    // End Restore App Name ! ###
    if (l_hQuit != NULL) {
      ReleaseMutex(l_hQuit);
      CloseHandle(l_hQuit);
    }
  }
  return FALSE;
}
