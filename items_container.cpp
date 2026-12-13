// Document modified at : Friday, March 19, 2010 2:19:13 AM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"
#include "job.h"
#include "items_container.h"
#include "logging.h"
#include "7zip/seven_zip_archive.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

ItemsContainer::ItemsContainer()
{}

ItemsContainer::~ItemsContainer()
{}

DWORD64 ItemsContainer::GetFilesSize()
{
  DWORD64 l_dword64Size = 0;
  int l_intCount = GetSize();
  for ( int cnt = 0; cnt < l_intCount; cnt++ )
  {
    l_dword64Size += m_caRootFolders[ cnt ]->GetSize();
  }
  return l_dword64Size;
}

DWORD64 ItemsContainer::GetMostHighSize()
{
  DWORD64 l_dword64Size = 0;
  int l_intCount = GetSize();
  for ( int cnt = 0; cnt < l_intCount; cnt++ )
  {
    m_caRootFolders[ cnt ]->GetMostHighSize( &l_dword64Size );
  }
  return l_dword64Size;
}

DWORD64 ItemsContainer::GetTypesCount( const TYPE_ITEM entryType )
{
  DWORD64 l_dword64Count = 0;
  int l_intCount = GetSize();
  for ( int cnt = 0; cnt < l_intCount; cnt++ )
  {
    l_dword64Count += m_caRootFolders[ cnt ]->GetTypesCount( entryType );
  }
  return l_dword64Count;
}

void ItemsContainer::AddFoldersContainer( LPFOLDERSCONTAINER containerPtr, BOOL l_boolEnum, bool useGitIgnore, const Job* job )
{
  LPENTRY entryPtr;
  LPFOLDER lp_ceFolder;
  entryPtr = containerPtr->GetFirstEntry();
  while ( entryPtr != NULL && ( !job || !job->IsStopRequested() ) )
  {
    lp_ceFolder = dynamic_cast< LPFOLDER >( entryPtr );
    if ( lp_ceFolder != NULL )
    {
      AddFolder( lp_ceFolder, l_boolEnum, useGitIgnore, job );
    }
    entryPtr = containerPtr->GetNextEntry();
  }
}

void ItemsContainer::AddFolder( LPFOLDER lp_ceFolder, BOOL l_boolEnum, bool useGitIgnore, const Job* job )
{
  LPITEMROOT itemRootPtr = new ItemRoot;
  m_caRootFolders.Add( itemRootPtr );
  itemRootPtr->SetUp( lp_ceFolder, l_boolEnum, useGitIgnore, job );
}

BOOL ItemsContainer::ReportErrors()
{
  BOOL result = TRUE;
  for ( int index = 0; index < GetSize(); ++index )
  {
    LPITEMROOT root = GetAt( index );
    const CString path = root->GetSourcePath();
    CString error( root->GetError());
    if ( !error.IsEmpty())
    {
      Logging::Error( L"Source %s was not used: its .gitignore rules could not be read. %s", path.GetString(), error.GetString());
      result = FALSE;
      continue;
    }
    const ItemRoot::ScanStatistics& found = root->GetStatistics();
    CString size;
    CEHelper::MakeBytesSizeString( &size, found.bytes );
    Logging::Info( L"Source %s: %I64u files in %I64u folders, %s. Left out: %I64u by filters, %I64u by .gitignore, %I64u folder links.",
                   path.GetString(), found.files, found.folders, size.GetString(), found.filtered, found.gitIgnored, found.links );
    if ( found.unreadable > 0 )
    {
      Logging::Warning( L"Source %s: %I64u folders could not be read and were skipped.", path.GetString(), found.unreadable );
      for ( const CString& example : found.unreadableExamples )
      {
        Logging::Warning( L"  Not readable: %s", example.GetString());
      }
      if ( found.unreadable > found.unreadableExamples.size())
      {
        Logging::Warning( L"  ... and %I64u more", found.unreadable - found.unreadableExamples.size());
      }
    }
  }
  return result;
}

