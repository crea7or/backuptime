// Document modified at : Friday, October 25, 2013 5:41:01 AM , by user : Pavel Sokolov , from computer : XPDEVELOPMENT
#include "stdafx.h"
#include "action_copy.h"
#include "action_copy_dialog.h"
#include "CEItemsContainer.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

ActionCopy::ActionCopy() : Action( TYPE_ACTION_COPY )
{
  mp_ceParentCopy = NULL;
  m_boolUnusedOption = FALSE;
}

ActionCopy::~ActionCopy()
{}

ActionCopy::ActionCopy( const ActionCopy &actionObject ) // copy
{
  *this = actionObject;
}

ActionCopy& ActionCopy::operator=( const ActionCopy & actionObject )
{
  Entry::operator =( actionObject );
  AdvancedFilter::operator =( actionObject );

  m_ceSourceFolders = actionObject.m_ceSourceFolders;
  m_ceDestinationFolders = actionObject.m_ceDestinationFolders;

  mp_ceParentCopy = LPACTIONCOPY( &actionObject );

  return *this;
}

bool ActionCopy::Save( picojson::object& entryObject )
{
  Action::Save( entryObject );
  AdvancedFilter::Save( entryObject );

  m_ceSourceFolders.Save( entryObject, "source_folders" );
  m_ceDestinationFolders.Save( entryObject, "destination_folders" );

  return true;
}

bool ActionCopy::Load( picojson::object& entryObject )
{
  Action::Load( entryObject );
  AdvancedFilter::Load( entryObject );

  m_ceSourceFolders.Load( entryObject, "source_folders" );
  m_ceDestinationFolders.Load( entryObject, "destination_folders" );

  return true;
}

LPENTRY ActionCopy::GetNewCopy()
{
  LPACTIONCOPY entryPtr = new ActionCopy;
  *entryPtr = *this;
  return entryPtr;
}

BOOL ActionCopy::StartAction()
{
  BOOL result = TRUE;

  // time of the last backup
  FILETIME l_stCurrentFileTime;
  GetSystemTimeAsFileTime( &l_stCurrentFileTime );
  // time of the last backup

  // precalculate time of next backup
  CalculateFullBackup( &l_stCurrentFileTime );
  // precalculate time of next backup

  CEItemsContainer l_ceItemsContainerSrc;
  CEItemsContainer l_ceItemsContainerDst;
  l_ceItemsContainerSrc.AddFoldersContainer( GetSourceFolders());
  l_ceItemsContainerDst.AddFoldersContainer( GetDestinationFolders(), FALSE );

  CString l_csTemp, l_csMessage;
  LPITEMROOT lp_ceItemRoot, lp_ceItemFromRoot;

  int l_intRootsCount = l_ceItemsContainerDst.GetSize();
  int l_intCount = l_ceItemsContainerSrc.GetSize();
  for ( int l_intInd = 0; l_intInd < l_intRootsCount; l_intInd++ )
  {
    lp_ceItemRoot = l_ceItemsContainerDst.GetAt( l_intInd );
    if ( lp_ceItemRoot->CreateLocaly( lp_ceItemRoot->GetName()))
    {
      if ( lp_ceItemRoot->IsAccessible())
      {
        m_dword64CopiedFiles = 0;
        m_dword64NotCopiedFiles = 0;
        m_dword64CopiedSize = 0;

        for ( int l_intCnt = 0; l_intCnt < l_intCount; l_intCnt++ )
        {
          lp_ceItemFromRoot = l_ceItemsContainerSrc.GetAt( l_intCnt );
          if ( lp_ceItemFromRoot->ActionCopy( lp_ceItemRoot, this ) == FALSE )
          {
            // to prevent error reset with next success
            result = FALSE;
          }
        }

        CString l_csTemp, l_csMessage, l_csName, l_csSize;
        Core()->GetLanguage()->GetString( 0, 0x31, &l_csTemp );
        lp_ceItemRoot->GetPath( &l_csName );
        CEHelper::MakeBytesSizeString( &l_csSize, m_dword64CopiedSize );
        l_csMessage.Format( l_csTemp, l_csName, m_dword64CopiedFiles, m_dword64NotCopiedFiles );
        l_csMessage += _T( " " ) + l_csSize;
        Core()->GetMessages()->AddMessage( l_csMessage, MICON_INFO );
      }
      else
      {
        result = FALSE;
        CString l_csTemp, l_csMessage, l_csName;
        Core()->GetLanguage()->GetString( 0, 0x30, &l_csTemp );
        lp_ceItemRoot->GetPath( &l_csName );
        l_csMessage.Format( l_csTemp, l_csName );
        Core()->GetMessages()->AddMessage( l_csMessage, MICON_ERROR );
      }
    }
  }

  if ( result )
  {
    UpdateValues( &l_stCurrentFileTime );
  }

  return result;
}

BOOL ActionCopy::Edit( DWORD )
{
  BOOL result = FALSE;
  ActionCopyDialog l_mfcDialog( this );
  if ( l_mfcDialog.DoModal() == IDOK )
  {
    result = TRUE;
  }
  return result;
}
