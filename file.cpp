// Document modified at : Wednesday, October 10, 2018 1:05:13 AM , by user : Pavel , from computer : CREA7OR
// Document modified at : Wednesday, July 09, 2014 7:08:43 PM , by user : Pavel Sokolov , from computer : XPDEVELOPMENT
#include "stdafx.h"
#include "checked_conversion.h"
#include "file.h"
#include "item.h"
#include "aclapi.h"
#include <shlobj.h>
#include <shlwapi.h>

CEFile::CEFile()
{
  m_hFile = INVALID_HANDLE_VALUE;
  m_boolCloseOnDelete = TRUE;
}

CEFile::CEFile( HANDLE l_hFile )
{
  m_hFile = l_hFile;
  m_boolCloseOnDelete = TRUE;
}

CEFile::CEFile( LPCWSTR lp_strFileName, DWORD l_dwordOpenFlags, HANDLE l_hTemplate )
{
  m_hFile = INVALID_HANDLE_VALUE;
  m_boolCloseOnDelete = TRUE;
  Open( lp_strFileName, l_dwordOpenFlags, l_hTemplate );
}

CEFile::~CEFile()
{
  if ( m_hFile != INVALID_HANDLE_VALUE && m_boolCloseOnDelete )
  {
    Close();
  }
}

CEFile* CEFile::Duplicate()
{
  // INVALID_HANDLE_VALUE is also the current-process pseudo handle, DuplicateHandle would accept it
  if ( m_hFile == INVALID_HANDLE_VALUE )
  {
    return NULL;
  }
  CEFile* lp_ceFile = new CEFile( INVALID_HANDLE_VALUE );
  HANDLE l_hFile;
  if ( ::DuplicateHandle( ::GetCurrentProcess(), m_hFile, ::GetCurrentProcess(), &l_hFile, 0, FALSE, DUPLICATE_SAME_ACCESS ))
  {
    lp_ceFile->m_hFile = l_hFile;
    lp_ceFile->m_csFileName = m_csFileName;
    // the duplicated handle is owned by the new object
    lp_ceFile->m_boolCloseOnDelete = TRUE;
  }
  else
  {
    delete lp_ceFile;
    lp_ceFile = NULL;
    CEFileError l_ceError( GetFileName());
  }
  return lp_ceFile;
}

BOOL CEFile::Open( LPCWSTR lp_strFileName, DWORD l_dwordOpenFlags, HANDLE l_hTemplate )
{
  BOOL result = FALSE;

  if ( m_hFile != INVALID_HANDLE_VALUE && m_boolCloseOnDelete )
  {
    Close();
  }
  m_hFile = INVALID_HANDLE_VALUE;
  m_csFileName.Empty();
  m_csFileName = lp_strFileName;
  // map read/write mode
  DWORD l_dwordAccess = 0;
  switch ( l_dwordOpenFlags & 3 )
  {
    case eModeRead:
      l_dwordAccess = GENERIC_READ;
      break;
    case eModeWrite:
      l_dwordAccess = GENERIC_WRITE;
      break;
    case eModeReadWrite:
      l_dwordAccess = GENERIC_READ | GENERIC_WRITE;
      break;
    default:
      ASSERT( FALSE );  // invalid share mode
  }

  // map share mode
  DWORD l_dwordShareMode = 0;
  switch ( l_dwordOpenFlags & 0x70 )    // map compatibility mode to exclusive
  {
    case eShareCompat:
    case eShareExclusive:
      l_dwordShareMode = 0;
      break;
    case eShareDenyWrite:
      l_dwordShareMode = FILE_SHARE_READ;
      break;
    case eShareDenyRead:
      l_dwordShareMode = FILE_SHARE_WRITE;
      break;
    case eShareDenyNone:
      l_dwordShareMode = FILE_SHARE_WRITE | FILE_SHARE_READ | FILE_SHARE_DELETE;
      break;
    default:
      ASSERT( FALSE );  // invalid share mode?
  }

  // map modeNoInherit flag
  SECURITY_ATTRIBUTES l_saAttr;
  l_saAttr.nLength = sizeof( l_saAttr );
  l_saAttr.lpSecurityDescriptor = NULL;
  // never leak file handles into launched processes, they would keep backup files locked
  l_saAttr.bInheritHandle = FALSE;

  // map creation flags
  DWORD l_dwordCreateFlag;
  if ( l_dwordOpenFlags & eModeCreate )
  {
    if ( l_dwordOpenFlags & eModeNoTruncate )
    {
      l_dwordCreateFlag = OPEN_ALWAYS;
    }
    else
    {
      l_dwordCreateFlag = CREATE_ALWAYS;
    }
  }
  else
  {
    l_dwordCreateFlag = OPEN_EXISTING;
  }
  // attempt file creation
  HANDLE l_hFile = ::CreateFile( LPCWSTR( m_csFileName ), l_dwordAccess, l_dwordShareMode, &l_saAttr, l_dwordCreateFlag, FILE_ATTRIBUTE_NORMAL, l_hTemplate );
  if ( l_hFile != INVALID_HANDLE_VALUE )
  {
    m_hFile = l_hFile;
    m_boolCloseOnDelete = TRUE;
    result = TRUE;
  }
  else
  {
    CEFileError l_ceError( GetFileName());
  }
  return result;
}

BOOL CEFile::Read( void* lp_voidBuffer, DWORD l_dwordCount, LPDWORD lp_dwordRead )
{
  BOOL result = FALSE;
  if ( l_dwordCount == 0 )
  {
    *lp_dwordRead = 0;
    return TRUE;
  }
  if ( ::ReadFile( m_hFile, lp_voidBuffer, l_dwordCount, lp_dwordRead, NULL ))
  {
    result = TRUE;
  }
  else
  {
    CEFileError l_ceError( GetFileName());
  }
  return result;
}

BOOL CEFile::Write( const LPVOID lp_voidBuffer, DWORD l_dwordCount, LPDWORD lp_dwordWritten )
{
  BOOL result = FALSE;
  if ( l_dwordCount == 0 )
  {
    *lp_dwordWritten = 0;
    return TRUE;
  }
  if ( ::WriteFile( m_hFile, lp_voidBuffer, l_dwordCount, lp_dwordWritten, NULL ))
  {
    result = TRUE;
  }
  else
  {
    CEFileError l_ceError( GetFileName());
  }
  return result;
}

BOOL CEFile::Seek( LONG l_longOffset, DWORD l_dwordFrom, LPDWORD lp_dwordNew )
{
  // SetFilePointer without the high part fails when the new position is above 4GB
  LARGE_INTEGER l_stResult;
  BOOL result = SetPosition( l_longOffset, l_dwordFrom, &l_stResult );
  if ( result && lp_dwordNew != NULL )
  {
    *lp_dwordNew = l_stResult.LowPart;
  }
  return result;
}

DWORD64 CEFile::GetPosition()
{
  DWORD64 l_dword64Offset = 0;
  LARGE_INTEGER l_stResult;
  if ( SetPosition( 0, FILE_CURRENT, &l_stResult ))
  {
    l_dword64Offset = l_stResult.QuadPart;
  }
  return l_dword64Offset;
}

BOOL CEFile::SetPosition( LONGLONG l_longlongNewPos, DWORD l_dwordMethod, LARGE_INTEGER*  lp_stPosResult )
{
  LARGE_INTEGER l_stResult, l_stOffset;
  l_stOffset.QuadPart = l_longlongNewPos;
  l_stResult.QuadPart = 0;
  BOOL result = ::SetFilePointerEx( m_hFile, l_stOffset, &l_stResult, l_dwordMethod );
  if ( result == FALSE )
  {
    CEFileError l_ceError( GetFileName());
  }
  if ( lp_stPosResult != NULL )
  {
    lp_stPosResult->QuadPart = l_stResult.QuadPart;
  }
  return result;
}

BOOL CEFile::Flush()
{
  BOOL result = FALSE;
  if ( ::FlushFileBuffers( m_hFile ))
  {
    result = TRUE;
  }
  else
  {
    CEFileError l_ceError( GetFileName());
  }
  return result;
}

BOOL CEFile::Close()
{
  BOOL result = TRUE;
  if ( m_hFile != INVALID_HANDLE_VALUE )
  {
    if ( !::CloseHandle( m_hFile ))
    {
      CEFileError l_ceError( GetFileName());
      result = FALSE;
    }
    m_hFile = INVALID_HANDLE_VALUE;
    m_boolCloseOnDelete = FALSE;
    m_csFileName.Empty();
  }
  return result;
}

DWORD64 CEFile::GetLength()
{
  LARGE_INTEGER l_stSize;
  l_stSize.QuadPart = 0;
  if ( !::GetFileSizeEx( m_hFile, &l_stSize ))
  {
    CEFileError l_ceError( GetFileName());
  }
  return DWORD64( l_stSize.QuadPart );
}

BOOL CEFile::GetLength( LPCWSTR lp_strFileName, DWORD64* lp_dword64Size )
{
  BOOL result = TRUE;
  WIN32_FIND_DATA l_stToFile;
  memset( &l_stToFile, 0, sizeof( WIN32_FIND_DATA ));
  if ( CEFile::GetStatus( lp_strFileName, &l_stToFile ))
  {
    *lp_dword64Size = l_stToFile.nFileSizeLow | ( DWORD64( l_stToFile.nFileSizeHigh ) << 32 );
  }
  else
  {
    result = FALSE;
  }
  return result;
}

BOOL CEFile::IsValid()
{
  if ( m_hFile != INVALID_HANDLE_VALUE )
  {
    return TRUE;
  }
  else
  {
    return FALSE;
  }
}

BOOL CEFile::CreateFolder( LPCWSTR lp_strName )
{
  if ( CreateDirectory( lp_strName, NULL ) == FALSE )
  {
    if ( GetLastError() != ERROR_ALREADY_EXISTS )
    {
      return FALSE;
    }
  }
  return TRUE;
}

BOOL CEFile::SetFileAttributes( LPCWSTR lp_strName, DWORD l_dwordAttr )
{
  BOOL result;
  result = ::SetFileAttributes( lp_strName, l_dwordAttr );
  if ( !result )
  {
    CEFileError l_ceError( lp_strName );
  }
  else
  {
    // EncryptFile needs exclusive access and rewrites the file, skip it when the file is already encrypted
    if (( l_dwordAttr & FILE_ATTRIBUTE_ENCRYPTED ) > 0 && ( ::GetFileAttributes( lp_strName ) & FILE_ATTRIBUTE_ENCRYPTED ) == 0 )
    {
      result = EncryptFile( lp_strName );
      if ( !result )
      {
        CEFileError l_ceError( lp_strName );
      }
    }
  }
  return result;
}

BOOL CEFile::SetFileAttributes( DWORD l_dwordAttr )
{
  return SetFileAttributes( m_csFileName, l_dwordAttr );
}

DWORD CEFile::GetFileAttributes( LPCWSTR lp_strName )
{
  DWORD l_dwordAttr = 0;
  l_dwordAttr = ::GetFileAttributes( lp_strName );
  if ( l_dwordAttr == INVALID_FILE_ATTRIBUTES )
  {
    CEFileError l_ceError( lp_strName );
  }
  return l_dwordAttr;
}

DWORD CEFile::GetFileAttributes()
{
  return GetFileAttributes( m_csFileName );
}

BOOL CEFile::GetFileTime( LPFILETIME lpCreationTime, LPFILETIME lpLastAccessTime, LPFILETIME lpLastWriteTime )
{
  BOOL result;
  result = ::GetFileTime( m_hFile, lpCreationTime, lpLastAccessTime, lpLastWriteTime );
  if ( !result )
  {
    CEFileError l_ceError( GetFileName());
  }
  return result;
}

BOOL CEFile::SetFileTime( LPFILETIME lpCreationTime, LPFILETIME lpLastAccessTime, LPFILETIME lpLastWriteTime )
{
  BOOL result;
  result = ::SetFileTime( m_hFile, lpCreationTime, lpLastAccessTime, lpLastWriteTime );
  if ( !result )
  {
    CEFileError l_ceError( GetFileName());
  }
  return result;
}

BOOL CEFile::GetStatus( WIN32_FIND_DATA* lp_stStatus )
{
  return GetStatus( m_csFileName, lp_stStatus );
}

BOOL CEFile::GetStatus( LPCWSTR fileNamePtr, WIN32_FIND_DATA* statusPtr )
{
  memset( statusPtr, 0, sizeof( WIN32_FIND_DATA ));

  // one metadata query: no directory enumeration, no recall of cloud files, works for drive roots
  WIN32_FILE_ATTRIBUTE_DATA data;
  if ( !::GetFileAttributesEx( fileNamePtr, GetFileExInfoStandard, &data ))
  {
    return FALSE;
  }
  statusPtr->dwFileAttributes = data.dwFileAttributes;
  statusPtr->ftCreationTime = data.ftCreationTime;
  statusPtr->ftLastAccessTime = data.ftLastAccessTime;
  statusPtr->ftLastWriteTime = data.ftLastWriteTime;
  statusPtr->nFileSizeHigh = data.nFileSizeHigh;
  statusPtr->nFileSizeLow = data.nFileSizeLow;
  _tcsncpy_s( statusPtr->cFileName, _countof( statusPtr->cFileName ), ::PathFindFileName( fileNamePtr ), _TRUNCATE );

  if (( statusPtr->dwFileAttributes & ( FILE_ATTRIBUTE_OFFLINE | FILE_ATTRIBUTE_RECALL_ON_DATA_ACCESS )) > 0 && ( statusPtr->dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY ) == 0 )
  {
    // must not block the sync engine or other readers, so share everything
    HANDLE file = CreateFile( fileNamePtr, 0, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL, OPEN_EXISTING, FILE_FLAG_OPEN_NO_RECALL, NULL );
    if ( file != INVALID_HANDLE_VALUE )
    {
      LARGE_INTEGER size{ 0 };
      FILETIME creationTime, lastAccessTime, lastWriteTime;
      if ( GetFileSizeEx( file, &size ) && ::GetFileTime( file, &creationTime, &lastAccessTime, &lastWriteTime ))
      {
        statusPtr->nFileSizeLow = size.LowPart;
        statusPtr->nFileSizeHigh = size.HighPart;
        statusPtr->ftCreationTime = creationTime;
        statusPtr->ftLastAccessTime = lastAccessTime;
        statusPtr->ftLastWriteTime = lastWriteTime;
      }
      CloseHandle( file );
    }
  }
  return TRUE;
}

BOOL CEFile::CopyFileAttributes( LPCWSTR lp_strFileFrom, LPCWSTR lp_strFileTo )
{
  BOOL result = FALSE;

  // the source is only queried by name, opening it exclusively failed on files in use
  WIN32_FIND_DATA l_stFromFile;
  if ( GetStatus( lp_strFileFrom, &l_stFromFile ))
  {
    CEFile l_ceFileTo;
    if ( l_ceFileTo.Open( lp_strFileTo, CEFile::eModeReadWrite | CEFile::eShareDenyWrite | CEFile::eModeNoTruncate ))
    {
      result = CopyFileAttributes( &l_stFromFile, &l_ceFileTo );
      l_ceFileTo.Close();
    }
  }
  else
  {
    CEFileError l_ceError( lp_strFileFrom );
  }

  return result;
}

BOOL CEFile::CopyFileAttributes( CEFile* lp_ceFileFrom, CEFile* lp_ceFileTo )
{
  BOOL result = FALSE;
  WIN32_FIND_DATA l_stFromFile;
  if ( lp_ceFileFrom->GetStatus( &l_stFromFile ))
  {
    result = CopyFileAttributes( &l_stFromFile, lp_ceFileTo );
  }
  return result;
}

BOOL CEFile::CopyFileAttributes( WIN32_FIND_DATA* lp_stFromFile, CEFile* lp_ceFileTo )
{
  BOOL result = FALSE;
  DWORD l_dwordToFileAttr = lp_ceFileTo->GetFileAttributes();
  if ( l_dwordToFileAttr != INVALID_FILE_ATTRIBUTES )
  {
    if (( l_dwordToFileAttr & FILE_ATTRIBUTE_READONLY ) > 0 )
    {
      l_dwordToFileAttr &= ~FILE_ATTRIBUTE_READONLY;
      lp_ceFileTo->SetFileAttributes( l_dwordToFileAttr );
    }
    if ( ::SetFileTime( lp_ceFileTo->GetHandle(), &lp_stFromFile->ftCreationTime, &lp_stFromFile->ftLastAccessTime, &lp_stFromFile->ftLastWriteTime ))
    {
      if ( lp_ceFileTo->SetFileAttributes( lp_stFromFile->dwFileAttributes ))
      {
        result = TRUE;
      }
    }
    else
    {
      CEFileError l_ceError( lp_ceFileTo->GetFileName());
    }
  }
  return result;
}

BOOL CEFile::CopyFolderAttributes( LPCWSTR lp_strFileFrom, LPCWSTR lp_strFileTo )
{
  BOOL result = FALSE;
  DWORD l_dwordToFileAttr;
  l_dwordToFileAttr = GetFileAttributes( lp_strFileFrom );
  // both helpers already report their errors, a second report would carry a stale error code
  if ( l_dwordToFileAttr != INVALID_FILE_ATTRIBUTES )
  {
    result = SetFileAttributes( lp_strFileTo, l_dwordToFileAttr );
  }
  return result;
}

BOOL CEFile::ShellCopy( LPCWSTR lp_strFileFrom, LPCWSTR lp_strFileTo )
{
  BOOL result = FALSE;
  if (lp_strFileFrom == NULL || lp_strFileTo == NULL) {
    return result;
  }

  size_t l_intSizeFrom = _tcslen( lp_strFileFrom );
  LPWSTR lp_strFrom = ( LPWSTR )malloc(( l_intSizeFrom + 2 ) * sizeof( TCHAR ));
  if (lp_strFrom == NULL) {
    return result;
  }
  memset( lp_strFrom, 0, ( l_intSizeFrom + 2 ) * sizeof( TCHAR ));
  memcpy( lp_strFrom, lp_strFileFrom, l_intSizeFrom * sizeof( TCHAR ));

  size_t l_intSizeTo = _tcslen( lp_strFileTo );
  LPWSTR lp_strTo = ( LPWSTR )malloc(( l_intSizeTo + 2 ) * sizeof( TCHAR ));
  if (lp_strTo == NULL) {
    free(lp_strFrom);
    return result;
  }

  memset( lp_strTo, 0, ( l_intSizeTo + 2 ) * sizeof( TCHAR ));
  memcpy( lp_strTo, lp_strFileTo, l_intSizeTo * sizeof( TCHAR ));

  SHFILEOPSTRUCT l_stFileOp;
  memset( &l_stFileOp, 0, sizeof( l_stFileOp ));

  l_stFileOp.hwnd = 0;
  l_stFileOp.wFunc = FO_COPY;
  l_stFileOp.pFrom = lp_strFrom;
  l_stFileOp.pTo = lp_strTo;
  l_stFileOp.fFlags = FOF_SILENT | FOF_NOCONFIRMATION | FOF_NOERRORUI | FOF_NOCONFIRMMKDIR;

  int l_intResult = SHFileOperation( &l_stFileOp );
  if ( l_intResult == 0 && !l_stFileOp.fAnyOperationsAborted )
  {
    result = TRUE;
  }

  free( lp_strFrom );
  free( lp_strTo );

  return result;
}

BOOL CEFile::IsAccessible( LPCWSTR lp_strFilename )
{
  return ::GetFileAttributes( lp_strFilename ) != INVALID_FILE_ATTRIBUTES;
}

BOOL CEFile::ApiCopy( LPCWSTR lp_strFileFrom, LPCWSTR lp_strFileTo )
{
  return CopyFileEx( lp_strFileFrom, lp_strFileTo, NULL, NULL, NULL, COPY_FILE_ALLOW_DECRYPTED_DESTINATION | 0x00000800 );  // 0x00000800 = COPY_FILE_COPY_SYMLINK
}

BOOL CEFile::IsSameFileTime( FILETIME* lp_strFileFirst, FILETIME* lp_strFileSecond, DWORD l_dwordResolution )
{
  if ( l_dwordResolution == 0 )
  {
    l_dwordResolution = 1;
  }
  DWORD64 l_dword64fileTime1 = ( lp_strFileFirst->dwLowDateTime | ( DWORD64( lp_strFileFirst->dwHighDateTime ) << 32 )) / l_dwordResolution;
  DWORD64 l_dword64fileTime2 = ( lp_strFileSecond->dwLowDateTime | ( DWORD64( lp_strFileSecond->dwHighDateTime ) << 32 )) / l_dwordResolution;
  return ( l_dword64fileTime1 == l_dword64fileTime2 );
}

BOOL CEFile::IsExist( LPCWSTR lp_strName )
{
  return IsAccessible( lp_strName );
}

BOOL CEFile::DeleteExist( LPCWSTR lp_strName )
{
  BOOL result = FALSE;
  if ( IsExist( lp_strName ))
  {
    result = CEFile::Remove( lp_strName );
  }
  return result;
}

BOOL CEFile::LockRange( DWORD l_dwordPos, DWORD l_dwordCount )
{
  BOOL result = FALSE;
  if ( ::LockFile( m_hFile, l_dwordPos, 0, l_dwordCount, 0 ))
  {
    result = TRUE;
  }
  else
  {
    CEFileError l_ceError( GetFileName());
  }
  return result;
}

BOOL CEFile::UnlockRange( DWORD l_dwordPos, DWORD l_dwordCount )
{
  BOOL result = FALSE;
  if ( ::UnlockFile( m_hFile, l_dwordPos, 0, l_dwordCount, 0 ))
  {
    result = TRUE;
  }
  else
  {
    CEFileError l_ceError( GetFileName());
  }
  return result;
}

BOOL CEFile::SetLength( DWORD l_dwordNewLen )
{
  BOOL result = FALSE;
  // Seek takes a signed LONG, lengths above 2GB would turn negative
  if ( SetPosition( LONGLONG( l_dwordNewLen ), FILE_BEGIN ))
  {
    if ( ::SetEndOfFile( m_hFile ))
    {
      result = TRUE;
    }
    else
    {
      CEFileError l_ceError( GetFileName());
    }
  }
  return result;
}

BOOL CEFile::Rename( LPCWSTR lp_strOldName, LPCWSTR lp_strNewName )
{
  BOOL result = FALSE;
  CString l_csPathOld = lp_strOldName;
  CString l_csPathNew = lp_strNewName;
  if ( ::MoveFile( LPCWSTR( l_csPathOld ), LPCWSTR( l_csPathNew )))
  {
    result = TRUE;
  }
  else
  {
    CEFileError l_ceError( lp_strOldName );
  }
  return result;
}

BOOL CEFile::Remove( LPCWSTR lpszFileName )
{
  BOOL result = FALSE;
  if ( ::DeleteFile( lpszFileName ))
  {
    result = TRUE;
  }
  else
  {
    CEFileError l_ceError( lpszFileName );
  }
  return result;
}

BOOL CEFile::RemoveFolder( LPCWSTR lpszFolderName )
{
  BOOL result = FALSE;
  if ( ::RemoveDirectory( lpszFolderName ))
  {
    result = TRUE;
  }
  else
  {
    CEFileError l_ceError( lpszFolderName );
  }
  return result;
}

int CEFile::GetFilesByMask( CStringArray* lp_csaNames, LPCWSTR lp_strPath, BOOL l_boolFodlers )
{
  CString l_csCurrentDir;
  BOOL l_boolDir = FALSE;
  CEFile::GetCurrentFolder( &l_csCurrentDir );
  l_csCurrentDir += lp_strPath;
  WIN32_FIND_DATA l_stFindFileData;
  HANDLE l_hHandle;
  l_hHandle = FindFirstFile( l_csCurrentDir, &l_stFindFileData );
  if ( l_hHandle == INVALID_HANDLE_VALUE )
  {
    return checked_conversion::Count<int>(lp_csaNames->GetSize());
  }
  for ( ;; )
  {
    if (( l_stFindFileData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY ) > 0 )
    {
      l_boolDir = TRUE;
    }
    else
    {
      l_boolDir = FALSE;
    }
    if ( l_boolFodlers == l_boolDir )
    {
      if ( _tcscmp( l_stFindFileData.cFileName, _T( "." )) != 0 && _tcscmp( l_stFindFileData.cFileName, _T( ".." )) != 0 )
      {
        lp_csaNames->Add( l_stFindFileData.cFileName );
      }
    }
    if ( !FindNextFile( l_hHandle, &l_stFindFileData ))
    {
      break;
    }
  }
  FindClose( l_hHandle );
  return checked_conversion::Count<int>(lp_csaNames->GetSize());
}

BOOL CEFile::GetCurrentFolder( CString* lp_csString )
{
  BOOL result = FALSE;
  lp_csString->Empty();
  DWORD l_dwordBufferSize = ::GetCurrentDirectory( 0, NULL );
  l_dwordBufferSize++;
  if ( ::GetCurrentDirectory( l_dwordBufferSize, lp_csString->GetBufferSetLength( l_dwordBufferSize )))
  {
    result = TRUE;
  }
  else
  {
    CEError l_ceError;
    l_ceError.ShowError();
  }
  lp_csString->ReleaseBuffer();
  CEHelper::CompleteSlash( lp_csString );
  return result;
}

CString CEFile::GetCurrentFolder()
{
  CString l_csPath;
  if ( !GetCurrentFolder( &l_csPath ))
  {
    l_csPath.Empty();
  }
  return l_csPath;
}

BOOL CEFile::IsDriveName( LPCWSTR lp_strName )
{
  BOOL result = FALSE;
  size_t l_intSize = _tcslen( lp_strName );
  if ( l_intSize > 1 && l_intSize < 4 )
  {
    if ( lp_strName[ 1 ] == 0x3a )
    {
      result = TRUE;
    }
    if ( l_intSize == 3 && lp_strName[ 2 ] != 92 )
    {
      result = FALSE;
    }
  }
  else if ( l_intSize > 4 )
  {
    if ( lp_strName[ 0 ] == 92 && lp_strName[ 1 ] == 92 ) // Shared resource
    {
      if ( CEHelper::CountTheSymbols( lp_strName, 92 ) == 3 )
      {
        result = TRUE;
      }
    }
  }
  return result;
}

BOOL CEFile::PickTheFolder( CWnd* mfcWndPtr, CString *lp_csFolder )
{
  BOOL result = FALSE;

  LPMALLOC		pMalloc;
  BROWSEINFO		bi;
  LPITEMIDLIST	pidl;

  ::ZeroMemory( &bi, sizeof( bi ));
  CString l_csStartPath;
  l_csStartPath = _T( "C:\\" );
  TCHAR	m_szSelectedFolder[ MAX_PATH ];
  memset( m_szSelectedFolder, 0, sizeof( m_szSelectedFolder ));

  // Gets the Shell's default allocator
  if ( ::SHGetMalloc( &pMalloc ) == NOERROR )
  {
    // Get help on BROWSEINFO struct - it's got all the bit settings.
    if ( mfcWndPtr != NULL )
    {
      bi.hwndOwner = mfcWndPtr->m_hWnd;
    }
    bi.pidlRoot = NULL;
    bi.pszDisplayName = m_szSelectedFolder;
    bi.lpszTitle = l_csStartPath;
    bi.ulFlags = 0x40 | BIF_RETURNFSANCESTORS | BIF_RETURNONLYFSDIRS | BIF_USENEWUI | BIF_EDITBOX;
    bi.lpfn = NULL;
    bi.lParam = ( LPARAM )( LPCWSTR )l_csStartPath;
    // This next call issues the dialog box.
    if (( pidl = ::SHBrowseForFolder( &bi )) != NULL )
    {
      if ( ::SHGetPathFromIDList( pidl, m_szSelectedFolder ))
      {
        // At this point pszBuffer contains the selected path
        lp_csFolder->Empty();
        *lp_csFolder = m_szSelectedFolder;
        result = TRUE;
      } // if
      // Free the PIDL allocated by SHBrowseForFolder.
      pMalloc->Free( pidl );
    } // if
    // Release the shell's allocator.
    pMalloc->Release();
  } // if
  return result;
}

BOOL CEFile::PickTheFile( CWnd* mfcWndPtr, CString *lp_csFolder, LPCWSTR lp_strMask )
{
  BOOL result = FALSE;

  TCHAR l_tcharFilePath[ MAX_PATH + 1 ];
  memset( l_tcharFilePath, 0, sizeof( l_tcharFilePath ));

  OPENFILENAME l_stOpenFile;   // initialization data
  memset( &l_stOpenFile, 0, sizeof( l_stOpenFile ));

  l_stOpenFile.lStructSize = sizeof( l_stOpenFile );
  l_stOpenFile.hwndOwner = mfcWndPtr->GetSafeHwnd();
  l_stOpenFile.lpstrFilter = lp_strMask;
  l_stOpenFile.lpstrFile = l_tcharFilePath;
  l_stOpenFile.nMaxFile = _countof( l_tcharFilePath );  // in characters, not bytes
  l_stOpenFile.Flags = OFN_ENABLESIZING | OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;
  if ( GetOpenFileName( &l_stOpenFile ))
  {
    if ( l_tcharFilePath[ 0 ] != 0 )
    {
      *lp_csFolder = l_tcharFilePath;
      result = TRUE;
    }
  }
  return result;
}

void CEFile::ReplaceBadSymbols( LPSTRING lp_csString )
{
  lp_csString->Replace( _T( ":" ), _T( "-" )); //  : -> -
  lp_csString->Replace( _T( "/" ), _T( "-" )); //  / -> -
  lp_csString->Replace( _T( "\\" ), _T( "-" )); //  \ -> -
  lp_csString->Replace( _T( "|" ), _T( "-" )); //  | -> -
  lp_csString->Replace( _T( "<" ), _T( "( " )); //  < -> (
  lp_csString->Replace( _T( ">" ), _T( " )" )); //  > -> )
  lp_csString->Replace( _T( "\"" ), _T( "'" )); //  " -> '
  lp_csString->Replace( _T( "*" ), _T( "+" )); //  * -> +
  lp_csString->Replace( _T( "?" ), _T( "-" )); //  ? -> -
}

BOOL CEFile::IsDots( LPCWSTR lp_strName )
{
  if ( _tcscmp( lp_strName, _T( "." )) != 0 && _tcscmp( lp_strName, _T( ".." )) != 0 )
  {
    return FALSE;
  }
  else
  {
    return TRUE;
  }
}
