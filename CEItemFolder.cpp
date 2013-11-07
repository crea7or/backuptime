// Document modified at : Monday, May 03, 2010 11:01:00 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CEItemFolder.cpp: implementation of the CEItemFolder class.
#include "stdafx.h"
#include "CEItemFile.h"
#include "CEItemFolder.h"
#include "CEItemRoot.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[]=__FILE__;
#define new DEBUG_NEW
#endif

CEItemFolder::CEItemFolder( CEItemFolder* lp_ceParentItemFolder ) : CEItem( lp_ceParentItemFolder )
{
	m_enType = TYPE_ITEM_FOLDER;
}

CEItemFolder::~CEItemFolder()
{
}

BOOL CEItemFolder::AddItem( const LPITEM lp_ceItem )
{
	BOOL l_boolResult = FALSE;
	if ( GetParentFolder() != NULL)
	{
		GetParentFolder()->AddItem( lp_ceItem );
		l_boolResult = TRUE;
	}
	return l_boolResult;
}

CEItemFolder* CEItemFolder::GetRoot()
{
	if ( GetParentFolder() == NULL )
	{
		return this;
	}
	else
	{
		return GetParentFolder()->GetRoot();
	}
}

BOOL CEItemFolder::RemoveLocaly( BOOL l_boolRemoveReadOnly )
{
	BOOL l_boolResult = FALSE;
	CString l_csRequest;
	GetPath( &l_csRequest );

	DWORD l_dwordAttr;
	if ( l_boolRemoveReadOnly )
	{
		l_dwordAttr = CEFile::GetFileAttributes( l_csRequest );
		if (( l_dwordAttr & FILE_ATTRIBUTE_READONLY ) > 0 )
		{
			l_dwordAttr ^= FILE_ATTRIBUTE_READONLY;
			CEFile::SetFileAttributes( l_csRequest, l_dwordAttr );
		}
	}

	l_boolResult = CEFile::RemoveFolder( l_csRequest );
	return l_boolResult;
}


void CEItemFolder::EnumLocalFolder( BOOL l_boolEnumerateSubFolders )
{
	HANDLE l_hHandle;
	CString l_csRequest;
	GetPath( &l_csRequest );
	CEHelper::CompleteSlash( &l_csRequest );
	l_csRequest += _T("*.*");
    WIN32_FIND_DATA l_stFindFileData;
	LPITEMFOLDER lp_ceItemFolder;
	LPITEMFILE lp_ceItemFile;
	BOOL l_boolFilterPass;

	LPITEMROOT lp_ceItemRoot = dynamic_cast< LPITEMROOT >( GetRoot());
	LPFILTERSCONTAINER lp_ceFilters = lp_ceItemRoot->GetFilters();

	l_hHandle =  FindFirstFile( l_csRequest , &l_stFindFileData );
    while( l_hHandle != INVALID_HANDLE_VALUE )  // First file find for enumeration
    {
		if( ! CEFile::IsDots( l_stFindFileData.cFileName ))
		{
			if ( l_stFindFileData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY )
			{
				if ( l_boolEnumerateSubFolders )
				{
					l_boolFilterPass = TRUE;
					if ( lp_ceFilters != NULL )
					{
						if ( lp_ceFilters->GetFlags()->GetFlag( enFILTERS_FOLDERS ))
						{
							l_boolFilterPass = lp_ceFilters->CheckThePath( &l_stFindFileData );
						}
					}
					if ( l_boolFilterPass )
					{
						lp_ceItemFolder = new CEItemFolder( this );
						lp_ceItemFolder->SetFindData( &l_stFindFileData );
						AddItem( lp_ceItemFolder );
						lp_ceItemFolder->EnumLocalFolder();
					}
				}
			}
			else
			{
				l_boolFilterPass = TRUE;
				if ( lp_ceFilters != NULL )
				{
					l_boolFilterPass = lp_ceFilters->CheckThePath( &l_stFindFileData );
				}
				if ( l_boolFilterPass )
				{
					lp_ceItemFile = new CEItemFile( this );
					lp_ceItemFile->SetFindData( &l_stFindFileData );
					AddItem( lp_ceItemFile );
				}
			}
		}
        if ( ! FindNextFile( l_hHandle, &l_stFindFileData ))
        {
			break;
        }
    }
    FindClose( l_hHandle );
}

//BOOL CEItemFolder::CopyLocaly( CEItemRoot* lp_ceItemRoot, const DWORD /*l_dwordCopyFlags*/, LPBYTE /*lp_byteBuffer*/, DWORD /*l_dwordSize*/ )
//{
//	BOOL l_boolResult = FALSE;
//	DWORD l_dwordAttr;
//	CString l_csFolder;
//	GetPath( &l_csFolder );
//	l_dwordAttr = CEFile::GetFileAttributes( l_csFolder );
//	l_csFolder.Empty();
//	GetPathByRoot( &l_csFolder, lp_ceItemRoot );
//	l_boolResult = CreateLocaly( l_csFolder );
//	if ( l_dwordAttr != INVALID_FILE_ATTRIBUTES )
//	{
//		CEFile::SetFileAttributes( l_csFolder, l_dwordAttr );
//	}
//	return l_boolResult;
//}

BOOL CEItemFolder::ActionCopy( CEItemRoot* lp_ceItemRoot, CEActionCopy* lp_ceAction )
{
	BOOL l_boolResult = FALSE;
	CString l_csFolderFrom, l_csFolderTo;
	GetPath( &l_csFolderFrom );

	GetPathByRoot( &l_csFolderTo, lp_ceItemRoot );
	l_boolResult = CreateLocaly( l_csFolderTo );
	if ( l_boolResult )
	{
		l_boolResult = CEFile::CopyFolderAttributes( l_csFolderFrom, l_csFolderTo, lp_ceAction->GetOptionCopyFileAccessRights());
	}

	return l_boolResult;
}

BOOL CEItemFolder::CreateLocaly( LPCTSTR lp_strFolderName )
{
	BOOL l_boolResult = FALSE;
	CString l_csError, l_csTemp;
	if( CEFile::CreateFolder( lp_strFolderName ))
	{
		l_boolResult = TRUE;
	}
	else
	{
		Core()->GetLanguage()->GetString( 0x00, 0x19, &l_csTemp );
		l_csError.Format( l_csTemp, lp_strFolderName );
		Core()->GetMessages()->AddMessage( l_csError, MICON_ERROR );
	}
	return 	l_boolResult;
}
