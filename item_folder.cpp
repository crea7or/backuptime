// Document modified at : Monday, May 03, 2010 11:01:00 PM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"
#include "job.h"
#include "item_file.h"
#include "item_folder.h"
#include "item_root.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

ItemFolder::ItemFolder( ItemFolder* lp_ceParentItemFolder ) : Item( lp_ceParentItemFolder )
{
  m_enType = TYPE_ITEM_FOLDER;
}

ItemFolder::~ItemFolder()
{}

BOOL ItemFolder::AddItem( const LPITEM itemPtr )
{
  BOOL result = FALSE;
  if ( GetParentFolder() != NULL )
  {
    GetParentFolder()->AddItem( itemPtr );
    result = TRUE;
  }
  return result;
}

ItemFolder* ItemFolder::GetRoot()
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

BOOL ItemFolder::RemoveLocaly( BOOL l_boolRemoveReadOnly, LPACTIONDELETE /*lp_ceActionDelete*/ )
{
  BOOL result = FALSE;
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

  result = CEFile::RemoveFolder( l_csRequest );
  return result;
}

void ItemFolder::EnumLocalFolder( BOOL l_boolEnumerateSubFolders, const Job* job )
{
  if ( job && job->IsStopRequested() )
  {
    return;
  }
  HANDLE l_hHandle;
  CString l_csRequest;
  GetPath( &l_csRequest );
  CEHelper::CompleteSlash( &l_csRequest );
  l_csRequest += _T( "*.*" );
  WIN32_FIND_DATA l_stFindFileData;
  LPITEMFOLDER itemPtrFolder;
  LPITEMFILE itemPtrFile;
  BOOL l_boolFilterPass;

  LPITEMROOT itemRootPtr = dynamic_cast< LPITEMROOT >( GetRoot());
  LPFILTERSCONTAINER lp_ceFilters = itemRootPtr->GetFilters();
  CString l_csDirectory;
  GetPath( &l_csDirectory );
  if ( !itemRootPtr->PrepareGitIgnore( l_csDirectory ))
  {
    return;
  }
  CEHelper::CompleteSlash( &l_csDirectory );

  l_hHandle = FindFirstFile( l_csRequest, &l_stFindFileData );
  if ( l_hHandle == INVALID_HANDLE_VALUE )
  {
    // e.g. "System Volume Information" on a drive root; reported, not silently empty
    const DWORD code = GetLastError();
    if ( code != ERROR_FILE_NOT_FOUND )
    {
      itemRootPtr->CountUnreadable( l_csDirectory, code );
    }
    return;
  }
  struct FindCloser
  {
    HANDLE handle;
    ~FindCloser() { FindClose( handle ); }
  } closer{ l_hHandle };
  while ( !job || !job->IsStopRequested() )
  {
    const bool isFolder = ( l_stFindFileData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY ) != 0;
    if ( CEFile::IsDots( l_stFindFileData.cFileName ))
    {
      // nothing to do
    }
    else if ( itemRootPtr->IsGitIgnored( l_csDirectory + l_stFindFileData.cFileName, isFolder ))
    {
      itemRootPtr->CountGitIgnored( l_csDirectory + l_stFindFileData.cFileName );
    }
    else
    {
      if ( isFolder && ( l_stFindFileData.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT ))
      {
        // a junction or folder symlink can lead back up the tree and never end
        itemRootPtr->CountLink( l_csDirectory + l_stFindFileData.cFileName );
      }
      else if ( isFolder )
      {
        if ( l_boolEnumerateSubFolders )
        {
          l_boolFilterPass = TRUE;
          if ( lp_ceFilters != NULL )
          {
            l_boolFilterPass = lp_ceFilters->CheckTheFolder( &l_stFindFileData );
          }
          if ( l_boolFilterPass )
          {
            itemRootPtr->CountFolder();
            itemPtrFolder = new ItemFolder( this );
            itemPtrFolder->SetFindData( &l_stFindFileData );
            AddItem( itemPtrFolder );
            itemPtrFolder->EnumLocalFolder( TRUE, job );
          }
          else
          {
            itemRootPtr->CountFiltered( l_csDirectory + l_stFindFileData.cFileName );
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
          itemRootPtr->CountFile(( DWORD64( l_stFindFileData.nFileSizeHigh ) << 32 ) | l_stFindFileData.nFileSizeLow );
          itemPtrFile = new ItemFile( this );
          itemPtrFile->SetFindData( &l_stFindFileData );
          AddItem( itemPtrFile );
        }
        else
        {
          itemRootPtr->CountFiltered( l_csDirectory + l_stFindFileData.cFileName );
        }
      }
    }
    if ( !FindNextFile( l_hHandle, &l_stFindFileData ))
    {
      const DWORD code = GetLastError();
      if ( code != ERROR_NO_MORE_FILES )
      {
        itemRootPtr->CountUnreadable( l_csDirectory, code );
      }
      break;
    }
  }
}

BOOL ItemFolder::ActionCopy( ItemRoot* /*itemRootPtr*/, LPACTIONCOPY /*lp_ceAction*/ )
{
  /*
  BOOL result = FALSE;
  CString l_csFolderFrom, l_csFolderTo;
  GetPath( &l_csFolderFrom );

  GetPathByRoot( &l_csFolderTo, itemRootPtr );
  result = CreateLocaly( l_csFolderTo );
  if ( result )
  {
    result = CEFile::CopyFolderAttributes( l_csFolderFrom, l_csFolderTo );
  }
  return result;
  */
  return TRUE;
}

BOOL ItemFolder::CreateLocaly(LPCWSTR folder_name_ptr)
{
  if (folder_name_ptr == NULL)
  {
    folder_name_ptr = m_csName.GetString();
  }
  BOOL result = FALSE;
  CString l_csError, l_csTemp;
  if (CEFile::CreateFolder(folder_name_ptr))
  {
    result = TRUE;
  }
  else
  {
    Core()->GetLanguage()->GetString(0x00, 0x19, &l_csTemp);
    l_csError.Format(l_csTemp.GetString(), folder_name_ptr);
    Core()->GetMessages()->AddMessage(l_csError, MICON_ERROR);
  }
  return 	result;
}
