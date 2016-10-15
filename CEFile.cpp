// Document modified at : Wednesday, July 09, 2014 7:08:43 PM , by user : Pavel Sokolov , from computer : XPDEVELOPMENT
#include "stdafx.h"
#include "CEFile.h"
#include "CEItem.h"
#include "Aclapi.h"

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

CEFile::CEFile( LPCTSTR lp_strFileName, DWORD l_dwordOpenFlags, HANDLE l_hTemplate )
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
	CEFile* lp_ceFile = new CEFile( INVALID_HANDLE_VALUE );
	HANDLE l_hFile;
	if ( ::DuplicateHandle( ::GetCurrentProcess(), m_hFile,	::GetCurrentProcess(), &l_hFile, 0, FALSE, DUPLICATE_SAME_ACCESS ))
	{
		lp_ceFile->m_hFile = l_hFile;
		lp_ceFile->m_boolCloseOnDelete = m_boolCloseOnDelete;
	}
	else
	{
		delete lp_ceFile;
		CEFileError l_ceError( GetFileName());
	}
	return lp_ceFile;
}

BOOL CEFile::Open( LPCTSTR lp_strFileName, DWORD l_dwordOpenFlags, HANDLE l_hTemplate )
{
	BOOL l_boolResult = FALSE;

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
	l_saAttr.bInheritHandle = ( l_dwordOpenFlags & eModeNoInherit ) == 0;
	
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
	HANDLE l_hFile = ::CreateFile( LPCTSTR( m_csFileName ), l_dwordAccess, l_dwordShareMode, &l_saAttr, l_dwordCreateFlag, FILE_ATTRIBUTE_NORMAL, l_hTemplate );
	if ( l_hFile != INVALID_HANDLE_VALUE )
	{
		m_hFile = l_hFile;
		m_boolCloseOnDelete = TRUE;
		l_boolResult = TRUE;
	}
	else
	{
		CEFileError l_ceError( GetFileName());
	}
	return l_boolResult;
}

BOOL CEFile::Read( void* lp_voidBuffer, DWORD l_dwordCount , LPDWORD lp_dwordRead )
{
	BOOL l_boolResult = FALSE;
	if ( l_dwordCount == 0 )
	{
		*lp_dwordRead = 0;
		return TRUE;
	}
	if ( ::ReadFile( m_hFile, lp_voidBuffer, l_dwordCount, lp_dwordRead, NULL ))
	{	
		l_boolResult = TRUE;
	}
	else
	{
		CEFileError l_ceError( GetFileName());
	}
	return l_boolResult;
}

BOOL CEFile::Write( const LPVOID lp_voidBuffer, DWORD l_dwordCount, LPDWORD lp_dwordWritten )
{
	BOOL l_boolResult = FALSE;
	if ( l_dwordCount == 0 )
	{
		*lp_dwordWritten = 0;
		return TRUE;
	}
	if ( ::WriteFile( m_hFile, lp_voidBuffer, l_dwordCount, lp_dwordWritten, NULL ))
	{	
		l_boolResult = TRUE;
	}
	else
	{
		CEFileError l_ceError( GetFileName());
	}
//	if ( lp_dwordWritten != NULL )
//	{
//		*lp_dwordWritten = l_dwordWritten;
//	}
	return l_boolResult;
}

BOOL CEFile::Seek( LONG l_longOffset, DWORD l_dwordFrom , LPDWORD lp_dwordNew )
{
	BOOL l_boolResult = FALSE;
	DWORD l_dwordNew = ::SetFilePointer( m_hFile, l_longOffset, NULL, l_dwordFrom );
	if ( l_dwordNew != INVALID_SET_FILE_POINTER )
	{
		l_boolResult = TRUE;
		if ( lp_dwordNew != NULL )
		{
			*lp_dwordNew  = l_dwordNew;
		}
	}
	else
	{
		CEFileError l_ceError( GetFileName());
	}
	return l_boolResult;
}
/*
BOOL CEFile::GetPosition( DWORD& l_dwordNewPosition )
{
	BOOL l_boolResult = FALSE;
	l_dwordNewPosition = ::SetFilePointer( m_hFile, 0, NULL, FILE_CURRENT );
	if ( l_dwordNewPosition != INVALID_SET_FILE_POINTER )
	{
		l_boolResult = TRUE;
	}
	else
	{
		CEFileError l_ceError( GetFileName());
	}
	return l_boolResult;
}
*/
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
	BOOL l_boolResult = FALSE;
	DWORD64 l_dword64Offset = 0;
	LARGE_INTEGER l_stResult, l_stOffset;
	l_stOffset.QuadPart = l_longlongNewPos;
	l_boolResult = ::SetFilePointerEx( m_hFile, l_stOffset, &l_stResult, l_dwordMethod );
	if( l_boolResult == FALSE )
	{
		CEFileError l_ceError( GetFileName());
	}
	else
	{
		l_dword64Offset = l_stResult.QuadPart;
	}
	if ( lp_stPosResult != NULL )
	{
		lp_stPosResult->QuadPart = l_stResult.QuadPart;
	}
	return l_boolResult;
}



BOOL CEFile::Flush()
{
	BOOL l_boolResult = FALSE;
	if ( ::FlushFileBuffers( m_hFile ))
	{	
		l_boolResult = TRUE;
	}
	else
	{
		CEFileError l_ceError( GetFileName());
	}
	return l_boolResult;
}

BOOL CEFile::Close()
{
	BOOL l_boolResult = TRUE;
	if ( m_hFile != INVALID_HANDLE_VALUE )
	{
		if( ! ::CloseHandle( m_hFile ))
		{
			CEFileError l_ceError( GetFileName());
			l_boolResult = FALSE;
		}
		m_hFile = INVALID_HANDLE_VALUE;
		m_boolCloseOnDelete = FALSE;
		m_csFileName.Empty();
	}
	return l_boolResult;
}

DWORD64 CEFile::GetLength()
{
	DWORD64 l_dword64size = 0;
	DWORD l_dwordHi, l_dwordLo;
	l_dwordLo = ::GetFileSize( m_hFile, &l_dwordHi );
	// If we failed ... 
	if ( l_dwordLo == INVALID_FILE_SIZE && ( GetLastError()) != NO_ERROR )
	{
		CEFileError l_ceError( GetFileName());
    }
	// End of error handler. 
	else
	{	
		l_dword64size = CEHelper::MakeDword64( l_dwordLo , l_dwordHi );
	}
	return l_dword64size;
}

BOOL CEFile::GetLength( LPCTSTR lp_strFileName , DWORD64* lp_dword64Size )
{
	BOOL l_boolResult = TRUE;
	WIN32_FIND_DATA l_stToFile;
	memset( &l_stToFile, 0, sizeof(WIN32_FIND_DATA ));
	if ( CEFile::GetStatus( lp_strFileName , &l_stToFile ))
	{
		*lp_dword64Size = l_stToFile.nFileSizeLow | ( DWORD64(l_stToFile.nFileSizeHigh) << 32 );
	}
	else
	{
		l_boolResult = FALSE;
	}
	return l_boolResult;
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

BOOL CEFile::CreateFolder( LPCTSTR lp_strName )
{
	if ( CreateDirectory( lp_strName , NULL ) == FALSE )
	{
		if ( GetLastError() != ERROR_ALREADY_EXISTS )
		{
			return FALSE;
		}
	}
	return TRUE;
}

BOOL CEFile::SetFileAttributes( LPCTSTR lp_strName, DWORD l_dwordAttr )
{
	BOOL l_boolResult;
	l_boolResult = ::SetFileAttributes( lp_strName, l_dwordAttr );
	if ( ! l_boolResult )
	{
		CEFileError l_ceError( lp_strName );
	}
	else
	{
		if (( l_dwordAttr & FILE_ATTRIBUTE_ENCRYPTED ) > 0 )
		{
			l_boolResult = EncryptFile( lp_strName );
			if ( ! l_boolResult )
			{
				CEFileError l_ceError( lp_strName );
			}
		}
	}
	return l_boolResult;
}

BOOL CEFile::SetFileAttributes( DWORD l_dwordAttr )
{
	return SetFileAttributes( m_csFileName, l_dwordAttr );
}

DWORD CEFile::GetFileAttributes( LPCTSTR lp_strName )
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
	BOOL l_boolResult;
	l_boolResult = ::GetFileTime( m_hFile, lpCreationTime, lpLastAccessTime, lpLastWriteTime );
	if ( ! l_boolResult )
	{
		CEFileError l_ceError( GetFileName());
	}
	return l_boolResult;
}

BOOL CEFile::SetFileTime( LPFILETIME lpCreationTime, LPFILETIME lpLastAccessTime, LPFILETIME lpLastWriteTime )
{
	BOOL l_boolResult;
	l_boolResult = ::SetFileTime( m_hFile, lpCreationTime, lpLastAccessTime, lpLastWriteTime );
	if ( ! l_boolResult )
	{
		CEFileError l_ceError( GetFileName());
	}
	return l_boolResult;
}
/*
BOOL CEFile::CopyFile( LPCTSTR lp_strFromName, LPCTSTR lp_strToName, const BOOL l_boolCopyAccessRights,  const LPBYTE lp_byteBuffer , const DWORD l_dwordBufferSize )
{
	BOOL l_boolResult = FALSE, l_boolCopy = TRUE, l_boolReadOnlyReset = FALSE;
	
	CString l_csMessage;
	
	WIN32_FIND_DATA l_stFromFile, l_stToFile;
	CEFile l_ceFromFile, l_ceToFile;
	CString l_csError, l_csTemp;
	DWORD l_dwordOpenFlags = CEFile::eModeReadWrite | CEFile::eShareExclusive;
	
	if ( GetStatus( lp_strFromName , &l_stFromFile ))
	{
		if ( GetStatus( lp_strToName , &l_stToFile ) == FALSE )
		{
			// we should create file
			l_dwordOpenFlags |= CEFile::eModeCreate;
			
			if (( l_stToFile.dwFileAttributes & FILE_ATTRIBUTE_READONLY ) > 0 )
			{
				// Read Only should be reset
				if ( CEFile::SetFileAttributes( lp_strToName, l_stToFile.dwFileAttributes & ~FILE_ATTRIBUTE_READONLY ))
				{
					l_boolReadOnlyReset = TRUE;
				}
				else
				{
					l_boolCopy = FALSE;
					CEFileError l_ceError( lp_strToName );
				}
			}
		}
		if ( l_boolCopy )
		{			
			if ( l_ceFromFile.Open( lp_strFromName , CEFile::eModeRead ))
			{
				if ( l_ceToFile.Open( lp_strToName, l_dwordOpenFlags ))
				{
					// set lenght may be neccessary for a class 3 security
					
					DWORD l_dwordOp;
					DWORD64 l_dword64ReadBytes;
					DWORD64 l_dword64FileLength;
					l_dword64FileLength = l_ceFromFile.GetLength();
					l_boolResult = TRUE;
					while( l_dword64FileLength != 0 )
					{
						l_dword64ReadBytes  = l_dword64FileLength;
						if ( l_dword64FileLength > l_dwordBufferSize )
						{
							l_dword64ReadBytes = l_dwordBufferSize;
						}
						if ( l_ceFromFile.Read( lp_byteBuffer, DWORD( l_dword64ReadBytes ), &l_dwordOp ))
						{
							if ( l_ceToFile.Write( lp_byteBuffer, DWORD( l_dword64ReadBytes ), &l_dwordOp ))
							{
								l_dword64FileLength -= l_dword64ReadBytes;
							}
							else
							{
								l_boolResult = FALSE;
								break;
							}
						}
						else
						{
							l_boolResult = FALSE;
							break;
						}
					};
					
					if ( l_boolResult )
					{
						l_boolResult = CEFile::CopyFileAttributes( &l_ceFromFile, &l_ceToFile );
					}
					else
					{
						if ( l_boolReadOnlyReset )
						{
							CEFile::SetFileAttributes( lp_strToName, l_stToFile.dwFileAttributes );
						}
					}
					l_ceToFile.Close();
				}
				l_ceFromFile.Close();
			}
		}
	}
	return l_boolResult;
}
*/
BOOL CEFile::GetStatus( WIN32_FIND_DATA* lp_stStatus )
{
	return GetStatus( m_csFileName , lp_stStatus );
}

BOOL CEFile::GetStatus( LPCTSTR lp_strFileName, WIN32_FIND_DATA* lp_stStatus )
{
	BOOL l_boolResult = FALSE;
	HANDLE l_hFind = FindFirstFile( lp_strFileName, lp_stStatus );
	if ( l_hFind != INVALID_HANDLE_VALUE )
	{
		l_boolResult = TRUE;
	}
	FindClose( l_hFind );
	return l_boolResult;
}

BOOL CEFile::CopyFileAttributes( LPCTSTR lp_strFileFrom, LPCTSTR lp_strFileTo )
{
	BOOL l_boolResult = FALSE;

	CEFile l_ceFileFrom, l_ceFileTo;
	if ( l_ceFileFrom.Open( lp_strFileFrom, CEFile::eModeRead ))
	{
		if ( l_ceFileTo.Open( lp_strFileTo, CEFile::eModeReadWrite | CEFile::eShareDenyWrite | CEFile::eModeNoTruncate ))
		{
			l_boolResult = CopyFileAttributes( &l_ceFileFrom, &l_ceFileTo );
			l_ceFileTo.Close();
		}
		l_ceFileFrom.Close();
	}
	
	return l_boolResult;
}

BOOL CEFile::CopyFileAttributes( CEFile* lp_ceFileFrom, CEFile* lp_ceFileTo )
{
	BOOL l_boolResult = FALSE;
	DWORD l_dwordToFileAttr;
	WIN32_FIND_DATA l_stFromFile;
	if ( lp_ceFileFrom->GetStatus( &l_stFromFile ))
	{
		l_dwordToFileAttr = lp_ceFileTo->GetFileAttributes();
		if (( l_dwordToFileAttr & FILE_ATTRIBUTE_READONLY ) > 0 )
		{
			l_dwordToFileAttr &= ~FILE_ATTRIBUTE_READONLY;
			lp_ceFileTo->SetFileAttributes( l_dwordToFileAttr );
		}
		if ( ::SetFileTime( lp_ceFileTo->GetHandle(), &l_stFromFile.ftCreationTime, &l_stFromFile.ftLastAccessTime, &l_stFromFile.ftLastWriteTime ))
		{
			if ( lp_ceFileTo->SetFileAttributes( l_stFromFile.dwFileAttributes ))
			{
// 				if ( l_boolCopyAccessRights )
// 				{
// 					PSECURITY_DESCRIPTOR lp_stSecurityDescriptor = NULL;
// 					PSID lp_sidOwner = NULL;
// 					PSID lp_sidGroup = NULL;
// 					PACL lp_Dacl = NULL;
// 					PACL lp_Sacl = NULL;
// 					if ( GetSecurityInfo( lp_ceFileFrom->GetHandle() , SE_FILE_OBJECT , DACL_SECURITY_INFORMATION | GROUP_SECURITY_INFORMATION | OWNER_SECURITY_INFORMATION | SACL_SECURITY_INFORMATION , &lp_sidOwner , &lp_sidGroup , &lp_Dacl , &lp_Sacl , &lp_stSecurityDescriptor))
// 					{
// 						//using psd
// 						if ( SetSecurityInfo( lp_ceFileTo->GetHandle(), SE_FILE_OBJECT , DACL_SECURITY_INFORMATION | GROUP_SECURITY_INFORMATION | OWNER_SECURITY_INFORMATION | SACL_SECURITY_INFORMATION , lp_sidOwner , lp_sidGroup , lp_Dacl , lp_Sacl ))
// 						{
// 							l_boolResult = TRUE;
// 						}
// 						else
// 						{
// 							CEFileError l_ceError( lp_ceFileTo->GetFileName() );
// 						}
// 						LocalFree( lp_stSecurityDescriptor);
// 					}
// 					else
// 					{
// 						CEFileError l_ceError( lp_ceFileFrom->GetFileName());
// 					}
// 				}
// 				else
//				{
//					l_boolResult = TRUE;
//				}
				l_boolResult = TRUE;
			}
		}
		else
		{
			CEFileError l_ceError( lp_ceFileTo->GetFileName());
		}
	}
	return l_boolResult;
}

BOOL CEFile::CopyFolderAttributes( LPCTSTR lp_strFileFrom, LPCTSTR lp_strFileTo )
{
	BOOL l_boolResult = FALSE;
	DWORD l_dwordToFileAttr;
//	WIN32_FIND_DATA l_stFromFile;
	l_dwordToFileAttr = GetFileAttributes( lp_strFileFrom );
	if ( l_dwordToFileAttr != INVALID_FILE_ATTRIBUTES )
	{
		if ( SetFileAttributes( lp_strFileTo, l_dwordToFileAttr ))
		{
			/*
			if ( l_boolCopyAccessRights )
			{
				PSECURITY_DESCRIPTOR lp_stSecurityDescriptor = NULL;
				PSID lp_sidOwner = NULL;
				PSID lp_sidGroup = NULL;
				PACL lp_Dacl = NULL;
				PACL lp_Sacl = NULL;
				if ( GetNamedSecurityInfo( LPTSTR( lp_strFileFrom ), SE_FILE_OBJECT , DACL_SECURITY_INFORMATION | GROUP_SECURITY_INFORMATION | OWNER_SECURITY_INFORMATION | SACL_SECURITY_INFORMATION , &lp_sidOwner , &lp_sidGroup , &lp_Dacl , &lp_Sacl , &lp_stSecurityDescriptor))
				{
					//using psd
					if ( SetNamedSecurityInfo( LPTSTR( lp_strFileTo ), SE_FILE_OBJECT , DACL_SECURITY_INFORMATION | GROUP_SECURITY_INFORMATION | OWNER_SECURITY_INFORMATION | SACL_SECURITY_INFORMATION , lp_sidOwner , lp_sidGroup , lp_Dacl , lp_Sacl ))
					{
						l_boolResult = TRUE;
					}
					else
					{
						CEFileError l_ceError( lp_strFileTo );
					}
					LocalFree( lp_stSecurityDescriptor);
				}
				else
				{
					CEFileError l_ceError( lp_strFileFrom);
				}
			}
			else
			{
				l_boolResult = TRUE;
			}
			*/
			l_boolResult = TRUE;
		}
		else
		{
			CEFileError l_ceError( lp_strFileTo);
		}
	}
	else
	{
		CEFileError l_ceError( lp_strFileFrom);
	}

	return l_boolResult;
}

BOOL CEFile::ShellCopy( LPCTSTR lp_strFileFrom, LPCTSTR lp_strFileTo )
{
	BOOL l_boolResult = FALSE;
		
	int l_intSizeFrom = _tcslen( lp_strFileFrom );
	LPWSTR lp_strFrom = (LPWSTR)malloc(( l_intSizeFrom + 2 ) * sizeof( TCHAR ));
	memset( lp_strFrom, 0, ( l_intSizeFrom + 2 ) * sizeof( TCHAR ));
	memcpy( lp_strFrom, lp_strFileFrom, l_intSizeFrom * sizeof( TCHAR ));

	int l_intSizeTo = _tcslen( lp_strFileTo );
	LPWSTR lp_strTo = (LPWSTR)malloc(( l_intSizeTo + 2 ) * sizeof( TCHAR ));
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
	if( l_intResult == 0 )
	{
		l_boolResult = TRUE;
	}

	free( lp_strFrom );
	free( lp_strTo );

	return l_boolResult;
}

BOOL CEFile::IsAccessible( LPCTSTR lp_strFilename, DWORD l_dwordRetries  )
{
	BOOL l_boolResult = FALSE;

	DWORD l_dwordAccess = GENERIC_READ | GENERIC_WRITE;

	// map share mode
	DWORD l_dwordShareMode = 0;

	// map modeNoInherit flag
	SECURITY_ATTRIBUTES l_saAttr;
	l_saAttr.nLength = sizeof( l_saAttr );
	l_saAttr.lpSecurityDescriptor = NULL;
	l_saAttr.bInheritHandle = TRUE;

	// map creation flags
	DWORD l_dwordCreateFlag = OPEN_EXISTING;
	
	HANDLE l_hFile;

	DWORD l_dwordLastError;
	// attempt file creation
	

	while ( l_dwordRetries > 0 )
	{
		l_hFile = ::CreateFile( lp_strFilename, l_dwordAccess, l_dwordShareMode, &l_saAttr, l_dwordCreateFlag, FILE_ATTRIBUTE_NORMAL, NULL );
		if ( l_hFile != INVALID_HANDLE_VALUE )
		{
			::CloseHandle( l_hFile );
			l_boolResult = TRUE;
			break;
		}
		else
		{
			l_dwordLastError = GetLastError();
			if ( l_dwordLastError == 0x05 )
			{
				l_dwordRetries--;
			}
			else
			{
				break;
			}
		}
	}

	return l_boolResult;
}

BOOL CEFile::ApiCopy( LPCTSTR lp_strFileFrom, LPCTSTR lp_strFileTo )
{
	return CopyFileEx( lp_strFileFrom, lp_strFileTo , NULL, NULL, NULL, COPY_FILE_ALLOW_DECRYPTED_DESTINATION | 0x00000800 ); // 0x00000800 = COPY_FILE_COPY_SYMLINK
}

BOOL CEFile::IsSameFileTime( FILETIME* lp_strFileFirst, FILETIME* lp_strFileSecond, DWORD l_dwordResolution )
{
	DWORD64 l_dword64fileTime1 = ( lp_strFileFirst->dwLowDateTime | ( DWORD64(lp_strFileFirst->dwHighDateTime) << 32 )) / l_dwordResolution;
	DWORD64 l_dword64fileTime2 = ( lp_strFileSecond->dwLowDateTime | ( DWORD64(lp_strFileSecond->dwHighDateTime) << 32 )) / l_dwordResolution;
	return ( l_dword64fileTime1 == l_dword64fileTime2 );
}

BOOL CEFile::IsExist( LPCTSTR lp_strName )
{
	WIN32_FIND_DATA l_stStatus;
	return ( GetStatus( lp_strName, &l_stStatus ));
}

BOOL CEFile::DeleteExist( LPCTSTR lp_strName )
{
	BOOL l_boolResult = FALSE;
	if ( IsExist(  lp_strName ))
	{
		l_boolResult = CEFile::Remove(  lp_strName );
	}
	return l_boolResult;
}

BOOL CEFile::LockRange( DWORD l_dwordPos, DWORD l_dwordCount )
{
	BOOL l_boolResult = FALSE;
	if ( ::LockFile( m_hFile, l_dwordPos, 0, l_dwordCount, 0 ))
	{
		l_boolResult = TRUE;
	}
	else
	{
		CEFileError l_ceError( GetFileName());
	}
	return l_boolResult;
}

BOOL CEFile::UnlockRange( DWORD l_dwordPos, DWORD l_dwordCount )
{
	BOOL l_boolResult = FALSE;
	if ( ::UnlockFile( m_hFile, l_dwordPos, 0, l_dwordCount, 0 ))
	{
		l_boolResult = TRUE;
	}
	else
	{
		CEFileError l_ceError( GetFileName());
	}
	return l_boolResult;
}

BOOL CEFile::SetLength( DWORD l_dwordNewLen )
{
	BOOL l_boolResult = FALSE;
	if ( Seek( l_dwordNewLen, eFileBegin ))
	{
		if ( ::SetEndOfFile( m_hFile ))
		{
			l_boolResult = TRUE;
		}
		else
		{
			CEFileError l_ceError( GetFileName());
		}
	}
	return l_boolResult;
}


BOOL CEFile::Rename( LPCTSTR lp_strOldName, LPCTSTR lp_strNewName )
{
	BOOL l_boolResult = FALSE;
	CString l_csPathOld = lp_strOldName;
	CString l_csPathNew = lp_strNewName;
	if ( ::MoveFile( LPCTSTR( l_csPathOld ), LPCTSTR( l_csPathNew )))
	{
		l_boolResult = TRUE;
	}
	else
	{
		CEFileError l_ceError( lp_strOldName );
	}
	return l_boolResult;
}

BOOL CEFile::Remove( LPCTSTR lpszFileName )
{
	BOOL l_boolResult = FALSE;
//	CString l_csPath = lpszFileName;
	if( ::DeleteFile( lpszFileName ))
	{
		l_boolResult = TRUE;
	}
	else
	{
		CEFileError l_ceError( lpszFileName );
	}
	return l_boolResult;
}

BOOL CEFile::RemoveFolder( LPCTSTR lpszFolderName )
{
	BOOL l_boolResult = FALSE;
//	CString l_csPath = lpszFileName;
	if( ::RemoveDirectory( lpszFolderName ))
	{
		l_boolResult = TRUE;
	}
	else
	{
		CEFileError l_ceError( lpszFolderName );
	}
	return l_boolResult;
}

int CEFile::GetFilesByMask( CStringArray* lp_csaNames , LPCTSTR lp_strPath , BOOL l_boolFodlers )
{
    CString l_csCurrentDir;
	BOOL l_boolDir = FALSE;
	CEFile::GetCurrentFolder( &l_csCurrentDir );
	l_csCurrentDir += lp_strPath;
    WIN32_FIND_DATA l_stFindFileData;
    HANDLE l_hHandle;
    l_hHandle =  FindFirstFile( l_csCurrentDir , &l_stFindFileData );
    while( l_hHandle != INVALID_HANDLE_VALUE )  // First file find for enumeration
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
			if( _tcscmp( l_stFindFileData.cFileName, _T( "." )) != 0 && _tcscmp( l_stFindFileData.cFileName, _T( ".." )) != 0 ) 
			{
	            lp_csaNames->Add(  l_stFindFileData.cFileName );
			}
		}
        if ( ! FindNextFile( l_hHandle, &l_stFindFileData ))
        {
			break;
        }
    }
    FindClose( l_hHandle );
	return lp_csaNames->GetSize();
}

BOOL CEFile::GetCurrentFolder( CString* lp_csString )
{
	BOOL l_boolResult = FALSE;
	lp_csString->Empty();
	DWORD l_dwordBufferSize = ::GetCurrentDirectory( 0 , NULL );
	l_dwordBufferSize++;
	if ( ::GetCurrentDirectory( l_dwordBufferSize , lp_csString->GetBufferSetLength(  l_dwordBufferSize )))
	{
		l_boolResult = TRUE;
	}
	else
	{
		CEError l_ceError;
		l_ceError.ShowError();
	}
	lp_csString->ReleaseBuffer();
	CEHelper::CompleteSlash( lp_csString );
	return l_boolResult;
}

CString CEFile::GetCurrentFolder()
{
	CString l_csPath;
	if( ! GetCurrentFolder( &l_csPath ))
	{
		l_csPath.Empty();
	}
	return l_csPath;
}

BOOL CEFile::IsDriveName( LPCTSTR lp_strName )
{
	BOOL l_boolResult = FALSE;
	int l_intSize = _tcslen( lp_strName );
	if ( l_intSize > 1 &&  l_intSize < 4 )
	{
		if ( lp_strName[ 1 ] == 0x3a )
		{
			l_boolResult = TRUE;
		}
		if ( l_intSize == 3 && lp_strName[ 2 ] != 92 )
		{
			l_boolResult = FALSE;
		}
	}
	else if ( l_intSize > 4 )
	{
		if ( lp_strName[ 0 ] == 92 && lp_strName[ 1 ] == 92 ) // Shared resource
		{
			if ( CEHelper::CountTheSymbols( lp_strName, 92 ) == 3 )
			{
				l_boolResult = TRUE;
			}
		}
	}
	return l_boolResult;
}

/*
BOOL CEFile::PickTheFolder( CWnd* lp_mfcWnd, CString *lp_csFolder )
{
	BOOL l_boolReturn = FALSE;
	CFileDialogST l_dlgWindow;
	CString l_csText;
	Core()->GetLanguage()->GetString( 0x00, 0x1E, &l_csText );
	if ( l_dlgWindow.SelectFolder( l_csText , _T( "c:\\" ), 0x40|BIF_RETURNFSANCESTORS | BIF_RETURNONLYFSDIRS | BIF_USENEWUI| BIF_EDITBOX, lp_mfcWnd ) == IDOK )
	{
		*lp_csFolder = l_dlgWindow.GetSelectedFolder();
		CEHelper::RemoveSlash( lp_csFolder );
		l_boolReturn = TRUE;
	}
	return l_boolReturn;
}
*/

BOOL CEFile::PickTheFolder( CWnd* lp_mfcWnd, CString *lp_csFolder )
{
	BOOL l_boolResult = FALSE;

	LPMALLOC		pMalloc;
	BROWSEINFO		bi;
	LPITEMIDLIST	pidl;
	
	::ZeroMemory( &bi, sizeof( bi ));
	CString l_csStartPath;
	l_csStartPath = _T("C:\\");
	TCHAR	m_szSelectedFolder[MAX_PATH];
	memset( m_szSelectedFolder,0, sizeof( m_szSelectedFolder ));

	
	// Gets the Shell's default allocator
	if ( ::SHGetMalloc( &pMalloc ) == NOERROR )
	{
		// Get help on BROWSEINFO struct - it's got all the bit settings.
		if ( lp_mfcWnd != NULL )
		{
			bi.hwndOwner = lp_mfcWnd->m_hWnd;
		}
		bi.pidlRoot = NULL;
		bi.pszDisplayName = m_szSelectedFolder;
		bi.lpszTitle = l_csStartPath;
		bi.ulFlags = 0x40|BIF_RETURNFSANCESTORS | BIF_RETURNONLYFSDIRS | BIF_USENEWUI| BIF_EDITBOX;
		bi.lpfn = NULL;
		bi.lParam = ( LPARAM )(LPCTSTR)l_csStartPath;
		// This next call issues the dialog box.
		if (( pidl = ::SHBrowseForFolder( &bi )) != NULL )
		{
			if ( ::SHGetPathFromIDList( pidl, m_szSelectedFolder ))
			{ 
				// At this point pszBuffer contains the selected path
				lp_csFolder->Empty();
				*lp_csFolder = m_szSelectedFolder;
				l_boolResult = TRUE;
			} // if
			// Free the PIDL allocated by SHBrowseForFolder.
			pMalloc->Free( pidl );
		} // if
		// Release the shell's allocator.
		pMalloc->Release();
	} // if
	


	return l_boolResult;
}



/*
BOOL CEFile::PickTheFile( CWnd* lp_mfcWnd, CString *lp_csFolder, LPCTSTR lp_strMask )
{
	BOOL l_boolReturn = FALSE;
	CFileDialogST l_dlgWindow( TRUE, NULL, NULL, OFN_FILEMUSTEXIST | OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST|OFN_ENABLESIZING|OFN_NOCHANGEDIR, lp_strMask , lp_mfcWnd );
	if ( l_dlgWindow.DoModal() == IDOK )
	{
		POSITION l_stPos;
		l_stPos = l_dlgWindow.GetStartPosition();
		while ( l_stPos != NULL )
		{
			*lp_csFolder = l_dlgWindow.GetNextPathName( l_stPos );
			l_boolReturn = TRUE;
			break;
		} // while
	}
	return l_boolReturn;
}
*/
BOOL CEFile::PickTheFile( CWnd* lp_mfcWnd, CString *lp_csFolder, LPCTSTR lp_strMask )
{
	BOOL l_boolResult = FALSE;

	TCHAR l_tcharFilePath[ MAX_PATH + 1];
	memset( l_tcharFilePath,0, sizeof( l_tcharFilePath ));

	OPENFILENAME l_stOpenFile;   // initialization data
	memset( &l_stOpenFile, 0, sizeof( l_stOpenFile ));

	l_stOpenFile.lStructSize = sizeof( l_stOpenFile );
	l_stOpenFile.hwndOwner = lp_mfcWnd->GetSafeHwnd();
	l_stOpenFile.lpstrFilter = lp_strMask;	
	l_stOpenFile.lpstrFile = l_tcharFilePath;
	l_stOpenFile.nMaxFile = sizeof( l_tcharFilePath );
	l_stOpenFile.Flags = OFN_ENABLESIZING | OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;
	if ( GetOpenFileName( &l_stOpenFile ))
	{
		DWORD l_dwordSizeFileName = _tcslen( l_tcharFilePath);
		if ( l_dwordSizeFileName > 0 )
		{
			lp_csFolder->Empty();
			_tcscpy( lp_csFolder->GetBufferSetLength( l_dwordSizeFileName), l_tcharFilePath );
			lp_csFolder->ReleaseBuffer();

			l_boolResult = TRUE;
		}
	}
	return l_boolResult;
}

/*
void CEFile::SelectFile
{
	OPENFILENAMEEX	l_stOpenFilenameEx;
	memset( &l_stOpenFilenameEx,0, sizeof( l_stOpenFilenameEx ));

	DWORD	l_dwordWinMajor = ( DWORD )( LOBYTE( LOWORD( ::GetVersion())));
	if ( l_dwordWinMajor >= 5 )
	{
		l_stOpenFilenameEx.lStructSize = sizeof( l_stOpenFilenameEx );
	}
	else
	{
		l_stOpenFilenameEx.lStructSize = sizeof( OPENFILENAME );
	}
	// Execute dialog
	if ( m_bOpenFileDialog )
	{
		bRetValue = ::GetOpenFileName( &m_ofn );
	}
	else
	{
		bRetValue = ::GetSaveFileName( &m_ofn );
	}
}*/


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

BOOL CEFile::IsDots( LPCTSTR lp_strName )
{
	if( _tcscmp( lp_strName , _T( "." )) != 0 && _tcscmp( lp_strName, _T( ".." )) != 0 ) 
	{
		return FALSE;
	}
	else
	{
		return TRUE;
	}
}

