// Document modified at : Saturday, March 20, 2010 4:17:06 AM , by user : Pavel Sokolov , from computer : CREA7OR
// CEUpdaterService.cpp: implementation of the CEUpdaterService class.

#include "stdafx.h"
#include "CEUpdaterService.h"
#include "CEUpdaterDlg.h"
#include "CEHTTPReader.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

CEUpdaterService::CEUpdaterService()
{}

CEUpdaterService::~CEUpdaterService()
{}

void CEUpdaterService::CheckForUpdates()
{
  CTime l_mfcTime = CTime::GetCurrentTime();
  DWORD l_dwordTime = DWORD( l_mfcTime.GetTime()); // 60*60*24*7

  if ( Core()->GetInterfaceSet()->m_boolCheckForUpdates && (( l_dwordTime - Core()->GetSystemSet()->m_dwordCheckedTime ) > ( 604800 ))) //            60*60*24*7
  {
    Core()->GetSystemSet()->m_dwordCheckedTime = l_dwordTime;

    DWORD l_dwordThreadId;
    m_hDownloadUpdateThread = CreateThread( NULL, 0, DownloadUpdateThread, NULL, 0, &l_dwordThreadId );
    if ( m_hDownloadUpdateThread != INVALID_HANDLE_VALUE )
    {
      CloseHandle( m_hDownloadUpdateThread );
    }
  }
}

DWORD CEUpdaterService::DownloadUpdateThread( LPVOID /*lp_voidParam*/ )
{
  Sleep( 5000 );
  CEHTTPReader l_ceHttpFile;
  l_ceHttpFile.AllocateBuffer( 6 );
  CString l_csBuildString, l_csDownloadPath, l_csUpdateName;
  DWORD l_dwordBuildNumber;
  DWORD l_dwordSize = l_ceHttpFile.GetInternetFileIntoMemory( BACKUPTIME_URL_BUILD_NUMBER );
  if ( l_dwordSize == 5 )
  {
    l_csBuildString = CEHelper::ASCIItoUNICODE( LPCSTR( l_ceHttpFile.GetBuffer()));
    l_dwordBuildNumber = 0;
    l_dwordBuildNumber += (( l_ceHttpFile.GetBuffer()[ 0 ] - 0x30 ) * 10000 );
    l_dwordBuildNumber += (( l_ceHttpFile.GetBuffer()[ 1 ] - 0x30 ) * 1000 );
    l_dwordBuildNumber += (( l_ceHttpFile.GetBuffer()[ 2 ] - 0x30 ) * 100 );
    l_dwordBuildNumber += (( l_ceHttpFile.GetBuffer()[ 3 ] - 0x30 ) * 10 );
    l_dwordBuildNumber += ( l_ceHttpFile.GetBuffer()[ 4 ] - 0x30 );
    if ( Core()->GetSystemSet()->m_dwordAppBuild < l_dwordBuildNumber && l_dwordBuildNumber > Core()->GetSystemSet()->m_dwordCheckedBuild )
    {
      Core()->GetSystemSet()->m_dwordCheckedBuild = l_dwordBuildNumber;

      l_ceHttpFile.AllocateBuffer( 16384 );
      l_dwordSize = l_ceHttpFile.GetInternetFileIntoMemory( BACKUPTIME_URL_INFO_FILE );

      CEUpdaterDlg l_ceDlg;
      l_ceDlg.SetMessage( l_ceHttpFile.GetBuffer(), l_ceHttpFile.GetBufferSize());
      if ( l_ceDlg.DoModal() == IDOK )
      {
        l_csDownloadPath = Core()->GetSystemSet()->m_csUpdateSavePath;
        CEHelper::CompleteSlash( &l_csDownloadPath );
        l_csDownloadPath += _T( "backuptime-" );
        l_csDownloadPath += l_csBuildString;
        l_csDownloadPath += _T( ".exe" );
        l_csUpdateName = l_csDownloadPath;
        l_csDownloadPath += _T( ".download" );


        CEHTTPReader l_ceHttpFile;
        if ( l_ceHttpFile.SaveInternetFileToDisk( BACKUPTIME_URL_SETUP_FILE, l_csDownloadPath ) > 0 )
        {
          if ( CEFile::IsExist( l_csUpdateName ))
          {
            CEFile::Remove( l_csUpdateName );
          }
          CEFile::Rename( l_csDownloadPath, l_csUpdateName );

          if ( Core()->GetLanguage()->Question( 0x06, l_csUpdateName ))
          {
            TCHAR l_strDrive[ _MAX_DRIVE ];
            TCHAR l_strDir[ _MAX_DIR ];

            CString l_csDir;
            _tsplitpath( l_csUpdateName, l_strDrive, l_strDir, NULL, NULL );
            l_csDir = l_strDrive;
            CEHelper::CompleteSlash( &l_csDir );
            l_csDir += l_strDir;
            ShellExecute( NULL, _T( "explore" ), l_csDir, NULL, NULL, SW_SHOW );
          }
        }

      }
    }
  }


  return 0;
}
