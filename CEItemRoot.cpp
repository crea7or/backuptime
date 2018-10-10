// Document modified at : Sunday, May 09, 2010 4:28:11 AM , by user : Pavel Sokolov , from computer : CREA7OR
// CEItemRoot.cpp: implementation of the CEItemRoot class.
#include "stdafx.h"
#include "CEItemRoot.h"
#include "CEItemFolder.h"
#include "CEItemFile.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

CEItemRoot::CEItemRoot( LPFOLDER lp_ceOwnerFolder ) : CEItemFolder( NULL )
{
  mp_ceOwnerFolder = lp_ceOwnerFolder;
  m_enType = TYPE_ITEM_ROOT;
}

CEItemRoot::~CEItemRoot()
{}

void CEItemRoot::SetUp( LPFOLDER lp_ceFolder, BOOL l_boolEnumerate )
{
  mp_ceOwnerFolder = lp_ceFolder;
  if ( mp_ceOwnerFolder != NULL )
  {
    SetName( mp_ceOwnerFolder->GetAlias());
    if ( mp_ceOwnerFolder->GetContent() == FALSE && CEFile::IsDriveName( GetName()) == FALSE && l_boolEnumerate == TRUE )
    {
      WIN32_FIND_DATA l_stData;
      if ( CEFile::GetStatus( GetName(), &l_stData ))
      {
        CString l_csNewFolder, l_csRootName;
        LPITEMFOLDER lp_ceItemFolder;
        int l_intSlashIndex;
        l_intSlashIndex = m_csName.ReverseFind( 0x005C ); //    \ <- symbol is 0x5C
        if ( l_intSlashIndex != -1 )
        {
          l_csNewFolder = m_csName.Right( m_csName.GetLength() - l_intSlashIndex - 1 );
          l_csRootName = m_csName.Left( l_intSlashIndex );
          SetName( l_csRootName );
          lp_ceItemFolder = new CEItemFolder;
          lp_ceItemFolder->SetFindData( &l_stData );
          lp_ceItemFolder->SetParentFolder( this );
          AddItem( lp_ceItemFolder );
          lp_ceItemFolder->EnumLocalFolder( mp_ceOwnerFolder->GetSubFolders());
        }
      }
    }
    else
    {
      if ( l_boolEnumerate )
      {
        EnumLocalFolder( mp_ceOwnerFolder->GetSubFolders());
      }
    }
  }
}

DWORD64 CEItemRoot::GetSize()
{
  DWORD64 l_dword64Size = 0;
  int l_intCount = m_caItems.GetSize();
  for ( int l_intCnt = 0; l_intCnt < l_intCount; l_intCnt++ )
  {
    l_dword64Size += m_caItems[ l_intCnt ]->GetSize();
  }
  return l_dword64Size;
}

DWORD64 CEItemRoot::GetTypesCount( const TYPE_ITEM l_enType )
{
  DWORD64 l_dword64Count = 0;
  int l_intCount = m_caItems.GetSize();
  for ( int l_intCnt = 0; l_intCnt < l_intCount; l_intCnt++ )
  {
    if ( m_caItems[ l_intCnt ]->GetType() == l_enType )
    {
      l_dword64Count++;
    }
  }
  return l_dword64Count;
}

BOOL CEItemRoot::RemoveItemsLocaly( const TYPE_ITEM l_enType, BOOL l_boolRemoveReadOnly, CEActionDelete* lp_ceActionDelete )
{
  BOOL l_boolResult = TRUE;
  int l_intCount = m_caItems.GetSize();
  while ( l_intCount > 0 )
  {
    l_intCount--;

    if ( m_caItems[ l_intCount ]->GetType() == l_enType )
    {
      if ( !m_caItems[ l_intCount ]->RemoveLocaly( l_boolRemoveReadOnly, lp_ceActionDelete ))
      {
        l_boolResult = FALSE;
      }
    }
  };

  return l_boolResult;
}

LPFILTERSCONTAINER CEItemRoot::GetFilters()
{
  LPFILTERSCONTAINER l_ceFiltersContainer = NULL;
  if ( GetOwner() != NULL )
  {
    l_ceFiltersContainer = GetOwner()->GetFilters();
  }
  return l_ceFiltersContainer;
}



void CEItemRoot::GetMostHighSize( DWORD64* lp_dword64size )
{
  int l_intCount = m_caItems.GetSize();
  for ( int l_intCnt = 0; l_intCnt < l_intCount; l_intCnt++ )
  {
    if ( m_caItems[ l_intCnt ]->GetSize() > *lp_dword64size )
    {
      *lp_dword64size = m_caItems[ l_intCnt ]->GetSize();
    }
  }
}

BOOL CEItemRoot::CreateLocaly( LPCTSTR lp_strFolderName )
{
  BOOL l_boolResult = TRUE;
  if ( !CEFile::IsDriveName( lp_strFolderName ))
  {
    l_boolResult = CEItemFolder::CreateLocaly( lp_strFolderName );
  }
  return l_boolResult;
}

/*
BOOL CEItemRoot::CopyLocaly( CEItemRoot* lp_ceItemRoot , const BOOL l_boolOnlyNew, LPBYTE lp_byteBuffer, DWORD l_dwordSize )
{
  BOOL l_boolResult = TRUE;
  int l_intCount = m_caItems.GetSize();
  for ( int l_intCnt = 0; l_intCnt < l_intCount; l_intCnt++ )
  {
    if ( ! m_caItems[ l_intCnt ]->CopyLocaly( lp_ceItemRoot, l_boolOnlyNew, lp_byteBuffer, l_dwordSize ))
    {
      l_boolResult = FALSE;
    }
  }
  return l_boolResult;
}
*/
BOOL CEItemRoot::ActionCopy( CEItemRoot* lp_ceItemRoot, CEActionCopy* lp_ceAction )
{
  BOOL l_boolResult = TRUE;
  int l_intCount = m_caItems.GetSize();
  for ( int l_intCnt = 0; l_intCnt < l_intCount; l_intCnt++ )
  {
    if ( !m_caItems[ l_intCnt ]->ActionCopy( lp_ceItemRoot, lp_ceAction ))
    {
      l_boolResult = FALSE;
    }
  }
  return l_boolResult;
}

BOOL CEItemRoot::ActionZip( const LP7ZIP lp_ce7ZipFile, CEAction7Zip* lp_ceAction )
{
  BOOL l_boolResult = TRUE;
  int l_intCount = m_caItems.GetSize();
  for ( int l_intCnt = 0; l_intCnt < l_intCount; l_intCnt++ )
  {
    if ( !m_caItems[ l_intCnt ]->ActionZip( lp_ce7ZipFile, lp_ceAction ))
    {
      l_boolResult = FALSE;
    }
  }
  return l_boolResult;
}



/*
BOOL CEItemRoot::Zip( const LP7ZIP lp_ce7ZipFile )
{
  BOOL l_boolResult = TRUE;
  int l_intCount = m_caItems.GetSize();
  for ( int l_intCnt = 0; l_intCnt < l_intCount; l_intCnt++ )
  {
    if ( ! m_caItems[ l_intCnt ]->Zip( lp_ce7ZipFile ))
    {
      l_boolResult = FALSE;
    }
  }
  return l_boolResult;
}

*/
