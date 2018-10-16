// Document modified at : Wednesday, February 07, 2007 01:11:36 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CEActionDelete.cpp: implementation of the CEActionDelete class.
#include "stdafx.h"
#include "CEActionDelete.h"
#include "CEActionDeleteDlg.h"
#include "CEItemsContainer.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

#define ACTION_DELETE_VERSION 2

CEActionDelete::CEActionDelete() : CEAction( TYPE_ACTION_DELETE )
{
  SetVersion( ACTION_DELETE_VERSION );
  m_boolDeleteFolders = TRUE;
  m_boolDeleteReadOnly = TRUE;
}

CEActionDelete::~CEActionDelete()
{}

CEActionDelete& CEActionDelete::operator=( const CEActionDelete& actionObject )
{
  CEEntry::operator =( actionObject );
  m_boolDeleteFolders = actionObject.m_boolDeleteFolders;
  m_ceSourceFolders = actionObject.m_ceSourceFolders;
  m_boolDeleteReadOnly = actionObject.m_boolDeleteReadOnly;

  return *this;
}

CEActionDelete::CEActionDelete( const CEActionDelete& actionObject )
{
  *this = actionObject;
}

BOOL CEActionDelete::Serialize( CArchive* lp_mfcArchive )
{
  BOOL l_boolResult = TRUE;
  l_boolResult = CEEntry::Serialize( lp_mfcArchive );
  if ( lp_mfcArchive->IsStoring() )
  {
    *lp_mfcArchive << m_boolDeleteFolders;
    *lp_mfcArchive << m_boolDeleteReadOnly;
  }
  else
  {
    *lp_mfcArchive >> m_boolDeleteFolders;
    if ( GetVersion() >= ACTION_DELETE_VERSION )
    {
      *lp_mfcArchive >> m_boolDeleteReadOnly;
    }
  }

  SetVersion( ACTION_DELETE_VERSION );

  m_ceSourceFolders.Serialize( lp_mfcArchive );
  return l_boolResult;
}

bool CEActionDelete::Save( picojson::object& entryObject )
{
  CEAction::Save( entryObject );

  entryObject[ "delete_folders" ] = picojson::value( m_boolDeleteFolders ? true : false );
  entryObject[ "delete_read_only" ] = picojson::value( m_boolDeleteReadOnly ? true : false );

  picojson::array sourceFolders;
  m_ceSourceFolders.Save( sourceFolders );
  entryObject[ "source_folders" ].set< picojson::value::array >( sourceFolders );

  return true;
}

bool CEActionDelete::Load( picojson::object& entryObject )
{
  CEAction::Load( entryObject );

  m_boolDeleteFolders = ( BOOL )picojson::getBool( entryObject, "delete_folders", false );
  m_boolDeleteReadOnly = ( BOOL )picojson::getBool( entryObject, "delete_read_only", false );

  auto sourceFoldersIter = entryObject.find( "source_folders" );
  if ( sourceFoldersIter != entryObject.end() && sourceFoldersIter->second.is<picojson::array>() )
  {
    m_ceSourceFolders.Load( sourceFoldersIter->second.get<picojson::array>() );
  }

  return true;
}

LPENTRY CEActionDelete::GetNewCopy()
{
  LPACTIONDELETE lp_ceEntry = new CEActionDelete;
  *lp_ceEntry = *this;
  return lp_ceEntry;
}

BOOL CEActionDelete::StartAction()
{
  BOOL l_boolResult = TRUE;
  CEItemsContainer l_ceItemsContainerSrc;
  l_ceItemsContainerSrc.AddFoldersContainer( GetSourceFolders() );
  LPITEMROOT lp_ceItemRoot;
  int l_intCount = l_ceItemsContainerSrc.GetSize();
  for ( int l_intCnt = 0; l_intCnt < l_intCount; l_intCnt++ )
  {
    lp_ceItemRoot = l_ceItemsContainerSrc.GetAt( l_intCnt );

    m_dword64CopiedFiles = 0;
    m_dword64NotCopiedFiles = 0;
    m_dword64CopiedSize = 0;

    if ( !lp_ceItemRoot->RemoveItemsLocaly( TYPE_ITEM_FILE, m_boolDeleteReadOnly, this ) )
    {
      l_boolResult = FALSE;
    }

    CString l_csTemp, l_csMessage, l_csName, l_csSize;
    Core()->GetLanguage()->GetString( 0, 0x34, &l_csTemp );
    lp_ceItemRoot->GetPath( &l_csName );
    CEHelper::MakeBytesSizeString( &l_csSize, m_dword64CopiedSize );
    l_csMessage.Format( l_csTemp, l_csName, m_dword64CopiedFiles, m_dword64NotCopiedFiles );
    l_csMessage += _T( " " ) + l_csSize;
    Core()->GetMessages()->AddMessage( l_csMessage, MICON_INFO );

    if ( m_boolDeleteFolders )
    {
      if ( !lp_ceItemRoot->RemoveItemsLocaly( TYPE_ITEM_FOLDER, m_boolDeleteReadOnly, this ) )
      {
        l_boolResult = FALSE;
      }
    }
  }
  return l_boolResult;
}

BOOL CEActionDelete::Edit( DWORD )
{
  BOOL l_boolResult = FALSE;
  CEActionDeleteDlg l_mfcDialog( this );
  if ( l_mfcDialog.DoModal() == IDOK )
  {
    l_boolResult = TRUE;
  }
  return l_boolResult;
}
