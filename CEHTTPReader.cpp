// Document modified at : Thursday, April 20, 2017 3:45:38 AM , by user : Pavel , from computer : CREA7OR
// CEHTTPReader.cpp: implementation of the CEHTTPReader class.
#include "stdafx.h"
#include "CEHTTPReader.h"


#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

CEHTTPReader::CEHTTPReader()
{
  CString l_csAgent = BACKUPTIME;
  SetUserAgent( l_csAgent );
}

CEHTTPReader::~CEHTTPReader()
{
  m_ceBuffer.FreeBuffer();
}

DWORD CEHTTPReader::GetInternetFileIntoMemory( LPCTSTR lp_strUrl )
{
  HINTERNET l_hInternetSession;
  HINTERNET l_hURL;
  DWORD l_dwordBytesRead = 0;
  BOOL l_boolResult;

  if ( m_ceBuffer.GetBufferSize() > 0 )
  {
    // Make internet connection.
    l_hInternetSession = InternetOpen( GetUserAgent(), INTERNET_OPEN_TYPE_PRECONFIG, NULL, NULL, 0 );
    if ( l_hInternetSession != NULL )
    {
      l_hURL = InternetOpenUrl( l_hInternetSession, lp_strUrl, NULL, 0, INTERNET_FLAG_DONT_CACHE, 0 );
      // Make connection to desired page.
      if ( l_hURL != NULL )
      {
        // Read page into memory buffer.
        l_boolResult = InternetReadFile( l_hURL, ( LPVOID )m_ceBuffer.GetBuffer(), m_ceBuffer.GetBufferSize(), &l_dwordBytesRead );
        if ( l_boolResult == FALSE )
        {
          l_dwordBytesRead = 0;
        }
      }
      // Close down connections.
      InternetCloseHandle( l_hURL );
    }

    // Close down connections.
    InternetCloseHandle( l_hInternetSession );
  }

  return l_dwordBytesRead;
}

DWORD CEHTTPReader::SaveInternetFileToDisk( LPCTSTR lp_strUrl, LPCTSTR lp_strPath )
{
  HINTERNET l_hInternetSession;
  HINTERNET l_hURL;
  DWORD l_dwordBytesRead = 0, l_dwordTotalRead = 0, l_dwordSaved;
  BOOL l_boolResult;

  m_ceBuffer.AllocateBuffer( 8192 );

  // Make internet connection.
  l_hInternetSession = InternetOpen( GetUserAgent(), INTERNET_OPEN_TYPE_PRECONFIG, NULL, NULL, 0 );
  if ( l_hInternetSession != NULL )
  {
    l_hURL = InternetOpenUrl( l_hInternetSession, lp_strUrl, NULL, 0, INTERNET_FLAG_DONT_CACHE, 0 );
    // Make connection to desired page.
    if ( l_hURL != NULL )
    {
      CEFile l_ceFile;
      if ( l_ceFile.Open( lp_strPath, CEFile::eModeReadWrite | CEFile::eModeCreate | CEFile::eModeNoTruncate ))
      {
        l_ceFile.SetLength( 0 );
        // Read page into memory buffer.
        do
        {
          l_boolResult = InternetReadFile( l_hURL, ( LPVOID )m_ceBuffer.GetBuffer(), m_ceBuffer.GetBufferSize(), &l_dwordBytesRead );
          l_dwordTotalRead += l_dwordBytesRead;
          if ( l_boolResult == TRUE && l_dwordBytesRead != 0 )
          {
            l_ceFile.Write( m_ceBuffer.GetBuffer(), l_dwordBytesRead, &l_dwordSaved );
          }
        } while ( l_boolResult == TRUE && l_dwordBytesRead != 0 );

        if ( l_boolResult == FALSE )
        {
          l_dwordTotalRead = 0;
        }
        l_ceFile.Close();
      }
    }
    // Close down connections.
    InternetCloseHandle( l_hURL );
  }

  // Close down connections.
  InternetCloseHandle( l_hInternetSession );

  m_ceBuffer.FreeBuffer();

  return l_dwordTotalRead;
}

