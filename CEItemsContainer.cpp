// Document modified at : Friday, March 19, 2010 2:19:13 AM , by user : Pavel Sokolov , from computer : CREA7OR
// CEItemsContainer.cpp: implementation of the CEItemsContainer class.
#include "stdafx.h"
#include "CEItemsContainer.h"
#include "7zip/CE7Zip.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

CEItemsContainer::CEItemsContainer()
{}

CEItemsContainer::~CEItemsContainer()
{}

DWORD64 CEItemsContainer::GetFilesSize()
{
  DWORD64 l_dword64Size = 0;
  int l_intCount = m_caRootFolders.GetSize();
  for ( int l_intCnt = 0; l_intCnt < l_intCount; l_intCnt++ )
  {
    l_dword64Size += m_caRootFolders[ l_intCnt ]->GetSize();
  }
  return l_dword64Size;
}

DWORD64 CEItemsContainer::GetMostHighSize()
{
  DWORD64 l_dword64Size = 0;
  int l_intCount = m_caRootFolders.GetSize();
  for ( int l_intCnt = 0; l_intCnt < l_intCount; l_intCnt++ )
  {
    m_caRootFolders[ l_intCnt ]->GetMostHighSize( &l_dword64Size );
  }
  return l_dword64Size;
}

DWORD64 CEItemsContainer::GetTypesCount( const TYPE_ITEM l_enType )
{
  DWORD64 l_dword64Count = 0;
  int l_intCount = m_caRootFolders.GetSize();
  for ( int l_intCnt = 0; l_intCnt < l_intCount; l_intCnt++ )
  {
    l_dword64Count += m_caRootFolders[ l_intCnt ]->GetTypesCount( l_enType );
  }
  return l_dword64Count;
}

void CEItemsContainer::AddFoldersContainer( LPFOLDERSCONTAINER lp_ceContainer, BOOL l_boolEnum )
{
  LPENTRY lp_ceEntry;
  LPFOLDER lp_ceFolder;
  lp_ceEntry = lp_ceContainer->GetFirstEntry();
  while ( lp_ceEntry != NULL )
  {
    lp_ceFolder = dynamic_cast< LPFOLDER >( lp_ceEntry );
    if ( lp_ceFolder != NULL )
    {
      AddFolder( lp_ceFolder, l_boolEnum );
    }
    lp_ceEntry = lp_ceContainer->GetNextEntry();
  }
}

void CEItemsContainer::AddFolder( LPFOLDER lp_ceFolder, BOOL l_boolEnum )
{
  LPITEMROOT lp_ceItemRoot = new CEItemRoot;
  m_caRootFolders.Add( lp_ceItemRoot );
  lp_ceItemRoot->SetUp( lp_ceFolder, l_boolEnum );
}

