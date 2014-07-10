// Document modified at : Wednesday, July 09, 2014 7:06:48 PM , by user : Pavel Sokolov , from computer : XPDEVELOPMENT
// CESettingsRunTime.cpp: implementation of the CESettingsRunTime class.
#include "stdafx.h"
#include "CESettingsRunTime.h"
#include "Lmcons.h"

char*	g_strInfo = NULL;
char*	g_strHardKey = NULL;
int	g_intTotal = 0;
int	g_intLeft = 0;

void __declspec( dllexport ) __stdcall GetRegistrationInformation( char* lp_strInfo )
{
	g_strInfo = lp_strInfo;
}

void __declspec( dllexport ) __stdcall GetTrialDays( int l_intTotal, int l_intLeft )
{
	g_intTotal = l_intTotal;
	g_intLeft = l_intLeft;
}

void __declspec( dllexport ) __stdcall GetHardwareID( char* lp_strHardwareID )
{
	g_strHardKey = lp_strHardwareID;
}

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[]=__FILE__;
#define new DEBUG_NEW
#endif

CESettingsRunTime::CESettingsRunTime() : CESettings( _T( "RunTime Settings" ))
{
	m_dwordRegNumber = 0;
	mp_strHardwareID = g_strHardKey;
	m_boolPrivelegiesForShutdown = TRUE;
	m_boolSilentForShutdown = FALSE;
	m_boolWindows8andLater = FALSE;

/*	
	m_intTotal = 30;
	DWORD l_dwordLeft = DWORD( AfxGetApp()->GetProfileInt( m_csSection , _T("RunTime Start"), DWORD( CTime::GetCurrentTime().GetTime()))); // 86400
	m_intLeft = m_intTotal - ( DWORD( CTime::GetCurrentTime().GetTime()) - l_dwordLeft ) / 86400;
	if ( l_dwordLeft == DWORD( CTime::GetCurrentTime().GetTime()))
	{
		AfxGetApp()->WriteProfileInt( m_csSection , _T("RunTime Start"), l_dwordLeft );
	}
*/
}

CESettingsRunTime::~CESettingsRunTime()
{
}

BOOL CESettingsRunTime::SaveSettings()
{
	return TRUE;
}

BOOL CESettingsRunTime::LoadSettings()
{
	BOOL l_boolResult = FALSE;
	
	DWORD l_dwordSize = GetCurrentDirectory( 0 , 0 );
	GetCurrentDirectory( l_dwordSize , m_csAppPath.GetBufferSetLength( l_dwordSize ));
	m_csAppPath.ReleaseBuffer();
	CEHelper::CompleteSlash( &m_csAppPath );
	m_csExePath = m_csAppPath + _T("BackUpTime.exe");


//   HKEY_CURRENT_USER\Software\CEZEO software\BackUpTime\RunTime Settings
//	  m_csExePath


	DWORD dwVersion = GetVersion();
	
    // Get the Windows version.
	
    DWORD dwMajorVersion = (DWORD)(LOBYTE(LOWORD(dwVersion)));
    DWORD dwMinorVersion = (DWORD)(HIBYTE(LOWORD(dwVersion)));

	if ( dwMajorVersion >= 6 && dwMinorVersion >= 2 )
	{
		m_boolWindows8andLater = TRUE;
	}
	

    // End NT check
	// Get local computer name
    DWORD l_dwordMachineSize = MAX_COMPUTERNAME_LENGTH + 1;
    GetComputerName( m_csComputerName.GetBufferSetLength( MAX_COMPUTERNAME_LENGTH + 1 ) ,  &l_dwordMachineSize );
    m_csComputerName.ReleaseBuffer( -1 );
	// Get User name of local computer
	DWORD l_dwordUserSize = ( UNLEN + 1 );
	BOOL l_boolReturn = GetUserName( m_csUserName.GetBufferSetLength(  UNLEN + 1 ) , &l_dwordUserSize );
	m_csUserName.ReleaseBuffer( -1 );
	if ( ! l_boolReturn )
	{
		m_csUserName = _T("Default");
	}
	// End get user name
	// Complete paths

	if ( CreateFoldersRetail())
	{
		l_boolResult = TRUE;
	}
	else
	{
		if ( CreateFoldersDebug())
		{
			l_boolResult = TRUE;
		}
	}

	AfxGetApp()->WriteProfileString( m_csSection , _T("m_csUserDataFolder"), m_csUserDataFolder );
	AfxGetApp()->WriteProfileString( m_csSection , _T("m_csExePath"), m_csExePath );
	

	CEHelper::CompleteSlash( &m_csUserDataFolder );

	m_hSystemTrayWnd = ::FindWindow(_T("Shell_TrayWnd"), _T(""));
	//
	REG_CRYPT_BEGIN
	DWORD l_dwordLicenses = 0;
	BYTE l_byteChar = 0;
    LPSTR lp_strStr = g_strInfo;
    LPSTR lp_strInfo;
	LPSTR lp_strLicense;
	if ( g_strInfo != NULL && strlen( g_strInfo ) > 0 )
	{
		do
		{
			l_byteChar = *lp_strStr;
			if ( l_byteChar == 0 )
			{
				break;
			}
			if ( l_byteChar == 35 )
			{
				lp_strLicense = lp_strStr + 1;
				lp_strStr += 3;
				lp_strInfo = lp_strStr;
				lp_strStr--;
				m_csRegInfo += _T("Key N: ");
			}
			else
			{
				m_csRegInfo += TCHAR( l_byteChar );
			}
			l_dwordLicenses ++;
			lp_strStr++;
		}while ( l_dwordLicenses < 128 );

		if ( ! CEHelper::GetHexFromText( lp_strLicense , 1 , m_dwordRegType ))
		{
			m_dwordRegType = 0;
		}
		if ( ! CEHelper::GetHexFromText( lp_strLicense+ 2  , 3 , m_dwordRegNumber ))
		{
			m_dwordRegNumber = 0;
		}
		else
		{
			memcpy( m_csID.GetBufferSetLength( 9 ), lp_strLicense, 8 );
			m_csID.ReleaseBuffer();
		}
	}
	REG_CRYPT_END
		
	m_boolPrivelegiesForShutdown = FALSE;
	HANDLE hToken; 
	TOKEN_PRIVILEGES tkp; 
	// Get a token for this process. 
	if ( OpenProcessToken(GetCurrentProcess(), TOKEN_ADJUST_PRIVILEGES | TOKEN_QUERY, &hToken )) 
	{
		if ( LookupPrivilegeValue( NULL, SE_SHUTDOWN_NAME, &tkp.Privileges[0].Luid))
		{
			tkp.PrivilegeCount = 1;  // one privilege to set    
			tkp.Privileges[0].Attributes = SE_PRIVILEGE_ENABLED; 
			
			// Get the shutdown privilege for this process. 
			AdjustTokenPrivileges(hToken, FALSE, &tkp, 0, (PTOKEN_PRIVILEGES)NULL, 0); 
			// Cannot test the return value of AdjustTokenPrivileges. 
			if (GetLastError() == ERROR_SUCCESS) 
			{
				m_boolPrivelegiesForShutdown = TRUE;
			}
		}
	}
	
	return l_boolResult;
}

BOOL CESettingsRunTime::CreateFoldersDebug()
{
	BOOL l_boolResult = FALSE;
	CString l_csAppData;
	if ( ! l_csAppData.IsEmpty())
	{
		CEHelper::CompleteSlash( &l_csAppData );
		l_csAppData += _T("Users\\");
		if ( CEFile::CreateFolder( l_csAppData ) == FALSE )
		{
			AfxMessageBox( _T("Cannot create the APPDATA folder")); //.Core()->GetLanguage()->Warning( 0x19 , l_csAppData );
			return FALSE;
		}
		else
		{
			CEHelper::CompleteSlash( &l_csAppData );
			l_csAppData += m_csUserName;
			if ( CEFile::CreateFolder( l_csAppData ) == FALSE )
			{
				AfxMessageBox( _T("Cannot create the APPDATA folder")); //Core()->GetLanguage()->Warning( 0x19 , l_csAppData );
				return FALSE;
			}
			else
			{
				m_csUserDataFolder = l_csAppData;
				l_boolResult = TRUE;
			}
		}
	}
	return l_boolResult;
}

BOOL CESettingsRunTime::CreateFoldersRetail()
{
	BOOL l_boolResult = FALSE;

	CString l_csAppData, l_csFolder;
	
	HRESULT l_hResult = SHGetFolderPath( NULL, CSIDL_APPDATA | CSIDL_FLAG_CREATE, NULL, SHGFP_TYPE_CURRENT, l_csAppData.GetBufferSetLength( _MAX_PATH ));
	l_csAppData.ReleaseBuffer();
	if ( l_hResult != S_OK )
	{
		l_csAppData.Empty();
	}

	l_hResult = SHGetFolderPath( NULL, CSIDL_PERSONAL | CSIDL_FLAG_CREATE, NULL, SHGFP_TYPE_CURRENT, m_csMyDocumentsPath.GetBufferSetLength( _MAX_PATH ));
	m_csMyDocumentsPath.ReleaseBuffer();
	if ( l_hResult != S_OK )
	{
		m_csMyDocumentsPath.Empty();
	}

	if ( ! l_csAppData.IsEmpty())
	{
		CEHelper::CompleteSlash( &l_csAppData );
		l_csAppData += _T("CEZEO software");
		if ( CEFile::CreateFolder( l_csAppData ) == FALSE )
		{
			AfxMessageBox( _T("Cannot create the APPDATA folder")); //.Core()->GetLanguage()->Warning( 0x19 , l_csAppData );
			return FALSE;
		}
		else
		{
			CEHelper::CompleteSlash( &l_csAppData );
			l_csAppData += _T("BackUpTime");
			if ( CEFile::CreateFolder( l_csAppData ) == FALSE )
			{
				AfxMessageBox( _T("Cannot create the APPDATA folder")); //.Core()->GetLanguage()->Warning( 0x19 , l_csAppData );
				return FALSE;
			}
			else
			{
				m_csUserDataFolder = l_csAppData;
				l_boolResult = TRUE;
			}
		}
	}
	return l_boolResult;
}
