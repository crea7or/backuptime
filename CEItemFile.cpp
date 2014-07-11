// Document modified at : Thursday, November 07, 2013 9:48:44 PM , by user : Pavel Sokolov , from computer : XPDEVELOPMENT
// CEItemFile.cpp: implementation of the CEItemFile class.
#include "stdafx.h"
#include "CEItemFile.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[]=__FILE__;
#define new DEBUG_NEW
#endif

CEItemFile::CEItemFile( CEItemFolder* lp_ceParentItemFolder ) : CEItem( lp_ceParentItemFolder )
{
	m_enType = TYPE_ITEM_FILE;
}

CEItemFile::~CEItemFile()
{
}

//BOOL CEItemFile::CopyLocaly( CEItemRoot* /*lp_ceItemRoot*/, const DWORD /*l_dwordCopyFlags*/, LPBYTE /*lp_byteBuffer*/, DWORD /*l_dwordSize*/ )
//{
//	return FALSE;
//}
/*
BOOL CEItemFile::CopyLocaly( CEItemRoot* lp_ceItemRoot, const DWORD l_dwordCopyFlags, LPBYTE lp_byteBuffer, DWORD l_dwordSize )
{
	BOOL l_boolResult = FALSE;
	CString l_csFromFile, l_csToFile, l_csError, l_csTemp;
	GetPath( &l_csFromFile );
	GetPathByRoot( &l_csToFile , lp_ceItemRoot );
	
	if ( Core()->GetRunTimeSet()->m_boolSystemCopy )
	{
		l_boolResult = CEFile::CopyFileSystem( l_csFromFile , l_csToFile , l_dwordCopyFlags );
	}
	else
	{
		l_boolResult = CEFile::CopyFile( l_csFromFile , l_csToFile , l_dwordCopyFlags, lp_byteBuffer, l_dwordSize );
	}

	if ( ! l_boolResult )
	{
		Core()->GetLanguage()->GetString( 0x00, 0x18, &l_csTemp );
		l_csError.Format( l_csTemp, l_csFromFile ,  l_csToFile );
		Core()->GetMessages()->AddMessage( l_csError, MICON_ERROR );
	}
	return l_boolResult;
}
*/

BOOL CEItemFile::ActionCopy( CEItemRoot* lp_ceItemRoot, CEActionCopy* lp_ceAction )
{
	BOOL l_boolResult = TRUE;

	CString l_csFromFile, l_csToFile, l_csError, l_csTemp, l_csMessage;
	GetPath( &l_csFromFile );
	GetPathByRoot( &l_csToFile , lp_ceItemRoot );
	WIN32_FIND_DATA l_stToFile;
	memset( &l_stToFile, 0, sizeof(WIN32_FIND_DATA ));
	DWORD l_dwordToAttrBackUp = 0;

	BOOL l_boolCopyFile = TRUE, l_boolFixTargetAttributes = FALSE;
	
	// only new or modified?
	if ( lp_ceAction->GetOptionOnlyNewAndModified())
	{
		if ( CompareFileTime( &m_ftLastWriteTime, lp_ceAction->GetTimeOfLastBackUpPtr()) < 0 ) 
		{
			// file is not so new
			// maybe a full backup?
			l_boolCopyFile = lp_ceAction->DoFullBackup();
		}
	}
	
	// copy a file
	if ( l_boolCopyFile )
	{
		//check target
		if ( CEFile::GetStatus( l_csToFile , &l_stToFile ))
		{
			// target file is found
			if ( CompareFileTime( &m_ftLastWriteTime, &l_stToFile.ftLastWriteTime ) > 0 )
			{
				l_dwordToAttrBackUp = l_stToFile.dwFileAttributes;
				// we have newer file! backup it but check the read only flag first
				if (( l_stToFile.dwFileAttributes & FILE_ATTRIBUTE_READONLY ) > 0 )
				{
					l_boolFixTargetAttributes = TRUE;
				}
				if (( l_stToFile.dwFileAttributes & FILE_ATTRIBUTE_HIDDEN ) > 0 )
				{
					l_boolFixTargetAttributes = TRUE;
				}
			}
			else
			{
				l_boolCopyFile = FALSE;
			}
		}
	}
	
	
	if ( l_boolCopyFile )
	{	
		//
		// System file copying
		//
		if ( l_boolFixTargetAttributes )
		{
			// readonly or hidden flag found, remove it
			l_stToFile.dwFileAttributes &= ~( FILE_ATTRIBUTE_READONLY | FILE_ATTRIBUTE_HIDDEN );
			if ( CEFile::SetFileAttributes( l_csToFile, l_stToFile.dwFileAttributes ) == FALSE )
			{
				l_boolCopyFile = FALSE;
				l_boolResult = FALSE;
				CEFileError l_ceError( l_csToFile );
			}
		}
		
		if ( l_boolCopyFile )
		{
			l_boolResult = CopyFileEx( l_csFromFile, l_csToFile , NULL, NULL, NULL, COPY_FILE_ALLOW_DECRYPTED_DESTINATION | 0x00000800 ); // 0x00000800 = COPY_FILE_COPY_SYMLINK
			if ( l_boolResult )
			{
				// Stats
				lp_ceAction->CountFileCopied();
				DWORD64 l_dword64SizeFile = l_stToFile.nFileSizeLow | ( DWORD64(l_stToFile.nFileSizeHigh) << 32 );
				lp_ceAction->AddCopiedSize( l_dword64SizeFile );
				// Stats

				l_boolResult = CEFile::CopyFileAttributes( l_csFromFile, l_csToFile );
			}
			else
			{
				// Stats
				lp_ceAction->CountFileNotCopied();
				// Stats

				// Restore original attributes if changed
				if ( l_boolFixTargetAttributes )
				{
					CEFile::SetFileAttributes( l_csToFile, l_dwordToAttrBackUp );
				}				
				CEFileError l_ceError( l_csFromFile );
			}
		}
	}
	
	// copy a file

	if ( l_boolCopyFile )
	{
		if ( l_boolResult )
		{
			if ( Core()->GetSystemSet()->m_boolIncludeCopiedFilesInLog )
			{
				Core()->GetLanguage()->GetString( 0x00, 0x2D, &l_csTemp );
				l_csMessage.Format( l_csTemp, l_csToFile );
				Core()->GetMessages()->AddMessage( l_csMessage , MICON_INFO );
			}
		}
		else
		{
			//
			Core()->GetLanguage()->GetString( 0x00, 0x18, &l_csTemp );
			l_csError.Format( l_csTemp, l_csFromFile ,  l_csToFile );
			Core()->GetMessages()->AddMessage( l_csError, MICON_ERROR );
		}
	}
	return l_boolResult;
}

BOOL CEItemFile::ActionZip( const LP7ZIP lp_ce7ZipFile,  CEAction7Zip* lp_ceAction  )
{
	BOOL l_boolResult = TRUE, l_boolZipFile = TRUE;
	CString l_csFullFileName, l_csShortFileName, l_csError, l_csTemp;
	GetPath( &l_csFullFileName );
	GetRelativePath( &l_csShortFileName );

	// only new or modified?
	if ( lp_ceAction->GetOptionOnlyNewAndModified())
	{
		if ( CompareFileTime( &m_ftLastWriteTime, lp_ceAction->GetTimeOfLastBackUpPtr()) < 0 ) 
		{
			// file is not so new
			// maybe a full backup?
			l_boolZipFile = lp_ceAction->DoFullBackup();
		}
	}
	
	if ( l_boolZipFile )
	{
		l_boolResult = lp_ce7ZipFile->AddFileToArchive( l_csShortFileName, l_csFullFileName );
		
		
		if ( l_boolResult )
		{
			//Stats
			lp_ceAction->CountFileCopied();
			DWORD64 l_dword64SizeFile = 0;
			if ( CEFile::GetLength( l_csFullFileName, &l_dword64SizeFile ))
			{
				lp_ceAction->AddCopiedSize( l_dword64SizeFile );
			}
			//Stats

			if ( Core()->GetSystemSet()->m_boolIncludeCopiedFilesInLog )
			{
				Core()->GetLanguage()->GetString( 0x00, 0x2E, &l_csTemp );
				l_csError.Format( l_csTemp, l_csFullFileName, lp_ce7ZipFile->GetArchiveName());
				Core()->GetMessages()->AddMessage( l_csError , MICON_INFO );
			}
		}
		else
		{
			//Stats
			lp_ceAction->CountFileNotCopied();
			//Stats

			//
			Core()->GetLanguage()->GetString( 0x00, 0x20, &l_csTemp );
			l_csError.Format( l_csTemp, l_csFullFileName );
			Core()->GetMessages()->AddMessage( l_csError, MICON_ERROR );
		}
	}
	
	return l_boolResult;
}

/*BOOL CEItemFile::Zip( const LP7ZIP lp_ce7ZipFile )
//{
	//BOOL l_boolResult = FALSE;
	//CString l_csFullFileName, l_csShortFileName, l_csError, l_csTemp;
	//GetPath( &l_csFullFileName );
	GetRelativePath( &l_csShortFileName );
	if ( lp_ce7ZipFile->AddFileToArchive( l_csShortFileName, l_csFullFileName ))
	{
		l_boolResult = TRUE;
	}
	else
	{
		Core()->GetLanguage()->GetString( 0x00, 0x20, &l_csTemp );
		l_csError.Format( l_csTemp, l_csFullFileName );
		Core()->GetMessages()->AddMessage( l_csError, MICON_ERROR );
	}
	return l_boolResult;
}*/

BOOL CEItemFile::RemoveLocaly( BOOL l_boolRemoveReadOnly, CEActionDelete* lp_ceActionDelete )
{
	BOOL l_boolResult;
	CString l_csFullFileName;
	GetPath( &l_csFullFileName );
	DWORD l_dwordAttr;
	if ( l_boolRemoveReadOnly )
	{
		l_dwordAttr = CEFile::GetFileAttributes( l_csFullFileName );
		if (( l_dwordAttr & FILE_ATTRIBUTE_READONLY ) > 0 )
		{
			l_dwordAttr ^= FILE_ATTRIBUTE_READONLY;
			CEFile::SetFileAttributes( l_csFullFileName, l_dwordAttr );
		}
	}
	
	DWORD64 l_dword64Size = 0;
	CEFile::GetLength( l_csFullFileName, &l_dword64Size );
	l_boolResult = CEFile::Remove( l_csFullFileName );

	// stats
	if ( l_boolResult )
	{
		lp_ceActionDelete->CountFileCopied();
		lp_ceActionDelete->AddCopiedSize( l_dword64Size );
	}
	else
	{
		lp_ceActionDelete->CountFileNotCopied();
	}
	// stats

	return l_boolResult;
}

