// Document modified at : Wednesday, February 07, 2007 01:11:36 PM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"
#include "job.h"
#include "logging.h"
#include "action_delete.h"
#include "action_delete_dialog.h"
#include "items_container.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

ActionDelete::ActionDelete() : Action( TYPE_ACTION_DELETE )
{
  m_boolDeleteFolders = TRUE;
  m_boolDeleteReadOnly = TRUE;
}

ActionDelete::~ActionDelete()
{}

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

BOOL ActionDelete::StartAction( const Job* jobPtr )
{
  BOOL result = TRUE;
  Logging::Info( L"Delete started. Delete folders: %s, delete read-only files: %s.", Logging::YesNo( m_boolDeleteFolders ),
                 Logging::YesNo( m_boolDeleteReadOnly ));
  GetSourceFolders()->LogFolders( L"Delete in" );
  ItemsContainer l_ceItemsContainerSrc;
  l_ceItemsContainerSrc.AddFoldersContainer( GetSourceFolders(), TRUE, false, jobPtr );
  if ( jobPtr && jobPtr->IsStopRequested() )
  {
    return FALSE;
  }
  l_ceItemsContainerSrc.ReportErrors();
  LPITEMROOT itemRootPtr;
  int l_intCount = l_ceItemsContainerSrc.GetSize();
  for ( int cnt = 0; cnt < l_intCount; cnt++ )
  {
    if ( jobPtr && jobPtr->IsStopRequested() )
    {
      return FALSE;
    }
    itemRootPtr = l_ceItemsContainerSrc.GetAt( cnt );

    m_dword64CopiedFiles = 0;
    m_dword64NotCopiedFiles = 0;
    m_dword64CopiedSize = 0;

    if ( !itemRootPtr->RemoveItemsLocaly( TYPE_ITEM_FILE, m_boolDeleteReadOnly, this, jobPtr ))
    {
      result = FALSE;
    }

    CString l_csTemp, l_csMessage, l_csName, l_csSize;
    Core()->GetLanguage()->GetString( 0, 0x34, &l_csTemp );
    itemRootPtr->GetPath( &l_csName );
    CEHelper::MakeBytesSizeString( &l_csSize, m_dword64CopiedSize );
    l_csMessage.Format(l_csTemp.GetString(), l_csName.GetString(), m_dword64CopiedFiles, m_dword64NotCopiedFiles);
    l_csMessage += _T( " " ) + l_csSize;
    Core()->GetMessages()->AddMessage( l_csMessage, MICON_INFO );

    if ( m_boolDeleteFolders )
    {
      if ( !itemRootPtr->RemoveItemsLocaly( TYPE_ITEM_FOLDER, m_boolDeleteReadOnly, this, jobPtr ))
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
