// Document modified at : Wednesday, February 07, 2007 01:11:36 PM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"
#include "action_delete.h"
#include "action_delete_dialog.h"
#include "CEItemsContainer.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

#define ACTION_DELETE_VERSION 2

ActionDelete::ActionDelete() : Action( TYPE_ACTION_DELETE )
{
  SetVersion( ACTION_DELETE_VERSION );
  m_boolDeleteFolders = TRUE;
  m_boolDeleteReadOnly = TRUE;
}

ActionDelete::~ActionDelete()
{}

ActionDelete& ActionDelete::operator=( const ActionDelete& actionObject )
{
  Entry::operator =( actionObject );
  m_boolDeleteFolders = actionObject.m_boolDeleteFolders;
  m_ceSourceFolders = actionObject.m_ceSourceFolders;
  m_boolDeleteReadOnly = actionObject.m_boolDeleteReadOnly;

  return *this;
}

ActionDelete::ActionDelete( const ActionDelete& actionObject )
{
  *this = actionObject;
}

BOOL ActionDelete::Serialize( CArchive* mfcArchivePtr )
{
  BOOL result = TRUE;
  result = Entry::Serialize( mfcArchivePtr );
  if ( mfcArchivePtr->IsStoring())
  {
    *mfcArchivePtr << m_boolDeleteFolders;
    *mfcArchivePtr << m_boolDeleteReadOnly;
  }
  else
  {
    *mfcArchivePtr >> m_boolDeleteFolders;
    if ( GetVersion() >= ACTION_DELETE_VERSION )
    {
      *mfcArchivePtr >> m_boolDeleteReadOnly;
    }
  }

  SetVersion( ACTION_DELETE_VERSION );

  m_ceSourceFolders.Serialize( mfcArchivePtr );
  return result;
}

bool ActionDelete::Save( picojson::object& entryObject )
{
  Action::Save( entryObject );

  entryObject[ "delete_folders" ] = picojson::value( m_boolDeleteFolders ? true : false );
  entryObject[ "delete_read_only" ] = picojson::value( m_boolDeleteReadOnly ? true : false );

  m_ceSourceFolders.Save( entryObject, "source_folders" );

  return true;
}

bool ActionDelete::Load( picojson::object& entryObject )
{
  Action::Load( entryObject );

  m_boolDeleteFolders = ( BOOL )picojson::getBool( entryObject, "delete_folders", false );
  m_boolDeleteReadOnly = ( BOOL )picojson::getBool( entryObject, "delete_read_only", false );

  m_ceSourceFolders.Load( entryObject, "source_folders" );

  return true;
}

LPENTRY ActionDelete::GetNewCopy()
{
  LPACTIONDELETE entryPtr = new ActionDelete;
  *entryPtr = *this;
  return entryPtr;
}

BOOL ActionDelete::StartAction()
{
  BOOL result = TRUE;
  CEItemsContainer l_ceItemsContainerSrc;
  l_ceItemsContainerSrc.AddFoldersContainer( GetSourceFolders());
  LPITEMROOT lp_ceItemRoot;
  int l_intCount = l_ceItemsContainerSrc.GetSize();
  for ( int l_intCnt = 0; l_intCnt < l_intCount; l_intCnt++ )
  {
    lp_ceItemRoot = l_ceItemsContainerSrc.GetAt( l_intCnt );

    m_dword64CopiedFiles = 0;
    m_dword64NotCopiedFiles = 0;
    m_dword64CopiedSize = 0;

    if ( !lp_ceItemRoot->RemoveItemsLocaly( TYPE_ITEM_FILE, m_boolDeleteReadOnly, this ))
    {
      result = FALSE;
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
      if ( !lp_ceItemRoot->RemoveItemsLocaly( TYPE_ITEM_FOLDER, m_boolDeleteReadOnly, this ))
      {
        result = FALSE;
      }
    }
  }
  return result;
}

BOOL ActionDelete::Edit( DWORD )
{
  BOOL result = FALSE;
  ActionDeleteDialog l_mfcDialog( this );
  if ( l_mfcDialog.DoModal() == IDOK )
  {
    result = TRUE;
  }
  return result;
}
