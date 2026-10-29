// Document modified at : Friday, March 19, 2010 2:19:13 AM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"
#include "items_container.h"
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
  int l_intCount = m_caRootFolders.GetSize();
  for ( int cnt = 0; cnt < l_intCount; cnt++ )
  {
    l_dword64Size += m_caRootFolders[ cnt ]->GetSize();
  }
  return l_dword64Size;
}

DWORD64 ItemsContainer::GetMostHighSize()
{
  DWORD64 l_dword64Size = 0;
  int l_intCount = m_caRootFolders.GetSize();
  for ( int cnt = 0; cnt < l_intCount; cnt++ )
  {
    m_caRootFolders[ cnt ]->GetMostHighSize( &l_dword64Size );
  }
  return l_dword64Size;
}

DWORD64 ItemsContainer::GetTypesCount( const TYPE_ITEM entryType )
{
  DWORD64 l_dword64Count = 0;
  int l_intCount = m_caRootFolders.GetSize();
  for ( int cnt = 0; cnt < l_intCount; cnt++ )
  {
    l_dword64Count += m_caRootFolders[ cnt ]->GetTypesCount( entryType );
  }
  return l_dword64Count;
}

void ItemsContainer::AddFoldersContainer( LPFOLDERSCONTAINER containerPtr, BOOL l_boolEnum, bool useGitIgnore )
{
  LPENTRY entryPtr;
  LPFOLDER lp_ceFolder;
  entryPtr = containerPtr->GetFirstEntry();
  while ( entryPtr != NULL )
  {
    lp_ceFolder = dynamic_cast< LPFOLDER >( entryPtr );
    if ( lp_ceFolder != NULL )
    {
      AddFolder( lp_ceFolder, l_boolEnum, useGitIgnore );
    }
    entryPtr = containerPtr->GetNextEntry();
  }
}

void ItemsContainer::AddFolder( LPFOLDER lp_ceFolder, BOOL l_boolEnum, bool useGitIgnore )
{
  LPITEMROOT itemRootPtr = new ItemRoot;
  m_caRootFolders.Add( itemRootPtr );
  itemRootPtr->SetUp( lp_ceFolder, l_boolEnum, useGitIgnore );
}

BOOL ItemsContainer::ReportErrors()
{
  BOOL result = TRUE;
  for ( int index = 0; index < GetSize(); ++index )
  {
    CString error( GetAt( index )->GetError());
    if ( !error.IsEmpty())
    {
      Core()->GetMessages()->AddMessage( L".gitignore: " + error, MICON_ERROR );
      result = FALSE;
    }
  }
  return result;
}

