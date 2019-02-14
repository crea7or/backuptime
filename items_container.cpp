// Document modified at : Friday, March 19, 2010 2:19:13 AM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"
#include "items_container.h"
#include "7zip/CE7Zip.h"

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
  for ( int l_intCnt = 0; l_intCnt < l_intCount; l_intCnt++ )
  {
    l_dword64Size += m_caRootFolders[ l_intCnt ]->GetSize();
  }
  return l_dword64Size;
}

DWORD64 ItemsContainer::GetMostHighSize()
{
  DWORD64 l_dword64Size = 0;
  int l_intCount = m_caRootFolders.GetSize();
  for ( int l_intCnt = 0; l_intCnt < l_intCount; l_intCnt++ )
  {
    m_caRootFolders[ l_intCnt ]->GetMostHighSize( &l_dword64Size );
  }
  return l_dword64Size;
}

DWORD64 ItemsContainer::GetTypesCount( const TYPE_ITEM entryType )
{
  DWORD64 l_dword64Count = 0;
  int l_intCount = m_caRootFolders.GetSize();
  for ( int l_intCnt = 0; l_intCnt < l_intCount; l_intCnt++ )
  {
    l_dword64Count += m_caRootFolders[ l_intCnt ]->GetTypesCount( entryType );
  }
  return l_dword64Count;
}

void ItemsContainer::AddFoldersContainer( LPFOLDERSCONTAINER containerPtr, BOOL l_boolEnum )
{
  LPENTRY entryPtr;
  LPFOLDER lp_ceFolder;
  entryPtr = containerPtr->GetFirstEntry();
  while ( entryPtr != NULL )
  {
    lp_ceFolder = dynamic_cast< LPFOLDER >( entryPtr );
    if ( lp_ceFolder != NULL )
    {
      AddFolder( lp_ceFolder, l_boolEnum );
    }
    entryPtr = containerPtr->GetNextEntry();
  }
}

void ItemsContainer::AddFolder( LPFOLDER lp_ceFolder, BOOL l_boolEnum )
{
  LPITEMROOT itemRootPtr = new ItemRoot;
  m_caRootFolders.Add( itemRootPtr );
  itemRootPtr->SetUp( lp_ceFolder, l_boolEnum );
}

