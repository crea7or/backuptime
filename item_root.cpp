// Document modified at : Sunday, May 09, 2010 4:28:11 AM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"
#include "checked_conversion.h"
#include "item_root.h"
#include "logging.h"
#include "item_folder.h"
#include "item_file.h"
#include "job.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

ItemRoot::ItemRoot( LPFOLDER lp_ceOwnerFolder ) : ItemFolder( NULL )
{
  mp_ceOwnerFolder = lp_ceOwnerFolder;
  m_enType = TYPE_ITEM_ROOT;
}

ItemRoot::~ItemRoot()
{}

void ItemRoot::CountFiltered( LPCWSTR path )
{
  ++statistics.filtered;
  Logging::Detail( L"Left out by filters: %s", path );
}

void ItemRoot::CountGitIgnored( LPCWSTR path )
{
  ++statistics.gitIgnored;
  Logging::Detail( L"Left out by .gitignore: %s", path );
}

void ItemRoot::CountLink( LPCWSTR path )
{
  ++statistics.links;
  Logging::Detail( L"Folder link not followed: %s", path );
}

void ItemRoot::CountUnreadable( LPCWSTR path, DWORD code )
{
  ++statistics.unreadable;
  if ( statistics.unreadableExamples.size() < 10 )
  {
    CString folder( path );
    folder.TrimRight( L'\\' );
    statistics.unreadableExamples.push_back( folder + L": " + Logging::WindowsError( code ));
  }
}

bool ItemRoot::PrepareGitIgnore( LPCWSTR directory )
{
  std::wstring relative, reason;
  if ( !useGitIgnore || !error.IsEmpty())
  {
    return error.IsEmpty() != FALSE;
  }
  if ( !GitIgnore::RelativePath( gitIgnoreRoot, directory, &relative ))
  {
    error.Format( L"the folder %s is not inside the source folder %s", directory, gitIgnoreRoot.c_str());
    return false;
  }
  const size_t before = gitIgnore.GetRuleCount();
  if ( !gitIgnore.LoadDirectory( gitIgnoreRoot, relative, &reason ))
  {
    error = reason.c_str();
    return false;
  }
  if ( gitIgnore.GetRuleCount() != before )
  {
    Logging::Detail( L"Using %Iu .gitignore rules from %s", gitIgnore.GetRuleCount() - before, directory );
  }
  return true;
}

bool ItemRoot::IsGitIgnored( LPCWSTR path, bool directory ) const
{
  std::wstring relative;
  return useGitIgnore && !gitIgnore.IsEmpty() && GitIgnore::RelativePath( gitIgnoreRoot, path, &relative ) &&
         gitIgnore.IsIgnoredEntry( relative, directory );
}

void ItemRoot::SetUp( LPFOLDER lp_ceFolder, BOOL l_boolEnumerate, bool l_boolUseGitIgnore, const Job* job )
{
  mp_ceOwnerFolder = lp_ceFolder;
  gitIgnore = GitIgnore();
  error.Empty();
  statistics = ScanStatistics();
  useGitIgnore = l_boolUseGitIgnore && lp_ceFolder != NULL && lp_ceFolder->GetFilters()->GetRespectGitIgnore();
  if ( useGitIgnore )
  {
    gitIgnoreRoot = lp_ceFolder->GetAlias();
  }
  if ( mp_ceOwnerFolder != NULL )
  {
    SetName( mp_ceOwnerFolder->GetAlias());
    if ( mp_ceOwnerFolder->GetContent() == FALSE && CEFile::IsDriveName( GetName()) == FALSE && l_boolEnumerate == TRUE )
    {
      WIN32_FIND_DATA l_stData;
      if ( CEFile::GetStatus( GetName(), &l_stData ))
      {
        CString l_csNewFolder, l_csRootName;
        LPITEMFOLDER itemPtrFolder;
        int l_intSlashIndex;
        l_intSlashIndex = m_csName.ReverseFind( 0x005C ); //    \ <- symbol is 0x5C
        if ( l_intSlashIndex != -1 )
        {
          l_csNewFolder = m_csName.Right( m_csName.GetLength() - l_intSlashIndex - 1 );
          l_csRootName = m_csName.Left( l_intSlashIndex );
          SetName( l_csRootName );
          itemPtrFolder = new ItemFolder;
          itemPtrFolder->SetFindData( &l_stData );
          itemPtrFolder->SetParentFolder( this );
          AddItem( itemPtrFolder );
          itemPtrFolder->EnumLocalFolder( mp_ceOwnerFolder->GetSubFolders(), job );
        }
      }
    }
    else
    {
      if ( l_boolEnumerate )
      {
        EnumLocalFolder( mp_ceOwnerFolder->GetSubFolders(), job );
      }
    }
  }
  if ( !error.IsEmpty())
  {
    // without all rules the result could include ignored files; use nothing
    RemoveAll();
  }
}

DWORD64 ItemRoot::GetSize()
{
  DWORD64 l_dword64Size = 0;
  int l_intCount = checked_conversion::Count<int>(m_caItems.GetSize());
  for ( int cnt = 0; cnt < l_intCount; cnt++ )
  {
    l_dword64Size += m_caItems[ cnt ]->GetSize();
  }
  return l_dword64Size;
}

DWORD64 ItemRoot::GetTypesCount( const TYPE_ITEM entryType )
{
  DWORD64 l_dword64Count = 0;
  int l_intCount = checked_conversion::Count<int>(m_caItems.GetSize());
  for ( int cnt = 0; cnt < l_intCount; cnt++ )
  {
    if ( m_caItems[ cnt ]->GetType() == entryType )
    {
      l_dword64Count++;
    }
  }
  return l_dword64Count;
}

BOOL ItemRoot::RemoveItemsLocaly( const TYPE_ITEM entryType, BOOL l_boolRemoveReadOnly, ActionDelete* lp_ceActionDelete, const Job* jobPtr )
{
  BOOL result = TRUE;
  int l_intCount = checked_conversion::Count<int>(m_caItems.GetSize());
  while ( l_intCount > 0 )
  {
    if ( jobPtr && jobPtr->IsStopRequested() )
    {
      return FALSE;
    }
    l_intCount--;
    if ( m_caItems[ l_intCount ]->GetType() == entryType )
    {
      if ( !m_caItems[ l_intCount ]->RemoveLocaly( l_boolRemoveReadOnly, lp_ceActionDelete ))
      {
        result = FALSE;
      }
    }
  };
  return result;
}

LPFILTERSCONTAINER ItemRoot::GetFilters()
{
  LPFILTERSCONTAINER l_ceFiltersContainer = NULL;
  if ( GetOwner() != NULL )
  {
    l_ceFiltersContainer = GetOwner()->GetFilters();
  }
  return l_ceFiltersContainer;
}

void ItemRoot::GetMostHighSize( DWORD64* lp_dword64size )
{
  int l_intCount = checked_conversion::Count<int>(m_caItems.GetSize());
  for ( int cnt = 0; cnt < l_intCount; cnt++ )
  {
    if ( m_caItems[ cnt ]->GetSize() > *lp_dword64size )
    {
      *lp_dword64size = m_caItems[ cnt ]->GetSize();
    }
  }
}

BOOL ItemRoot::CreateLocaly(LPCWSTR folder_name_ptr)
{
  BOOL result = TRUE;
  if (folder_name_ptr == NULL)
  {
    folder_name_ptr = m_csName.GetString();
  }
  if (!CEFile::IsDriveName(folder_name_ptr))
  {
    result = ItemFolder::CreateLocaly(folder_name_ptr);
  }
  return result;
}

BOOL ItemRoot::ActionCopy( ItemRoot* itemRootPtr, LPACTIONCOPY lp_ceAction )
{
  return ActionCopy( itemRootPtr, lp_ceAction, NULL );
}

BOOL ItemRoot::ActionCopy( ItemRoot* itemRootPtr, LPACTIONCOPY lp_ceAction, const Job* jobPtr )
{
  BOOL result = TRUE;
  int l_intCount = checked_conversion::Count<int>(m_caItems.GetSize());
  for ( int cnt = 0; cnt < l_intCount; cnt++ )
  {
    if ( jobPtr && jobPtr->IsStopRequested() )
    {
      return FALSE;
    }
    if ( !m_caItems[ cnt ]->ActionCopy( itemRootPtr, lp_ceAction ))
    {
      result = FALSE;
    }
  }
  return result;
}

BOOL ItemRoot::ActionZip( const LP7ZIP lp_ce7ZipFile, LPACTION7ZIP lp_ceAction )
{
  BOOL result = TRUE;
  int l_intCount = checked_conversion::Count<int>(m_caItems.GetSize());
  for ( int cnt = 0; cnt < l_intCount; cnt++ )
  {
    if ( !m_caItems[ cnt ]->ActionZip( lp_ce7ZipFile, lp_ceAction ))
    {
      result = FALSE;
    }
  }
  return result;
}
