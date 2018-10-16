// Document modified at : Friday, October 25, 2013 5:41:01 AM , by user : Pavel Sokolov , from computer : XPDEVELOPMENT
// CEActionCopy.cpp: implementation of the CEActionCopy class.
#include "stdafx.h"
#include "CEActionCopy.h"
#include "CEActionCopyDlg.h"
#include "CEItemsContainer.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

//  0 - initial
//  1 - added size is changed
//  2 - added differential copy
#define ACTION_COPY_VERSION 2

CEActionCopy::CEActionCopy() : CEAction( TYPE_ACTION_COPY )
{
  m_byteVersion = ACTION_COPY_VERSION;
  mp_ceParentCopy = NULL;
  m_boolUnusedOption = FALSE;
}

CEActionCopy::~CEActionCopy()
{}

CEActionCopy::CEActionCopy( const CEActionCopy &actionObject ) // copy
{
  *this = actionObject;
}

CEActionCopy& CEActionCopy::operator=( const CEActionCopy & actionObject )
{
  CEEntry::operator =( actionObject );
  CEAdvancedFilter::operator =( actionObject );

  m_ceSourceFolders = actionObject.m_ceSourceFolders;
  m_ceDestinationFolders = actionObject.m_ceDestinationFolders;

  mp_ceParentCopy = LPACTIONCOPY( &actionObject );

  return *this;
}

BOOL CEActionCopy::Serialize( CArchive* lp_mfcArchive )
{
  BOOL l_boolResult = TRUE;

  l_boolResult = CEEntry::Serialize( lp_mfcArchive );

  if ( l_boolResult )
  {
    if ( lp_mfcArchive->IsStoring())
    {
      l_boolResult = CEAdvancedFilter::Serialize( lp_mfcArchive );
      *lp_mfcArchive << m_boolUnusedOption;
    }
    else
    {
      if ( m_byteVersion < 2 )
      {
        *lp_mfcArchive >> m_dwordCopyFullSourceEveryValue; // m_intCheckType
        *lp_mfcArchive >> m_boolOnlyNewAndModified; // formely m_boolIfSizeChanged
        *lp_mfcArchive >> m_boolOnlyNewAndModified;
        m_boolOnlyNewAndModified = FALSE;
        m_dwordCopyFullSourceEveryValue = 0;
      }
      else
      {
        l_boolResult = CEAdvancedFilter::Serialize( lp_mfcArchive );
        *lp_mfcArchive >> m_boolUnusedOption;
      }
    }
  }
  m_byteVersion = ACTION_COPY_VERSION;

  m_ceSourceFolders.Serialize( lp_mfcArchive );
  m_ceDestinationFolders.Serialize( lp_mfcArchive );

  return l_boolResult;
}


bool CEActionCopy::Save( picojson::object& entryObject )
{
  CEAction::Save( entryObject );
  CEAdvancedFilter::Save( entryObject );

  picojson::array sourceFolders;
  m_ceSourceFolders.Save( sourceFolders );
  entryObject[ "source_folders" ].set< picojson::value::array >( sourceFolders );

  picojson::array destinationFolders;
  m_ceDestinationFolders.Save( destinationFolders );
  entryObject[ "destination_folders" ].set< picojson::value::array >( destinationFolders );

  return true;
}

bool CEActionCopy::Load( picojson::object& entryObject )
{
  CEAction::Load( entryObject );
  CEAdvancedFilter::Load( entryObject );

  auto sourceFoldersIter = entryObject.find( "source_folders" );
  if ( sourceFoldersIter != entryObject.end() && sourceFoldersIter->second.is<picojson::array>() )
  {
    m_ceSourceFolders.Load( sourceFoldersIter->second.get<picojson::array>() );
  }

  auto destinationFoldersIter = entryObject.find( "destination_folders" );
  if ( destinationFoldersIter != entryObject.end() && destinationFoldersIter->second.is<picojson::array>() )
  {
    m_ceDestinationFolders.Load( destinationFoldersIter->second.get<picojson::array>() );
  }

  return true;
}

LPENTRY CEActionCopy::GetNewCopy()
{
  LPACTIONCOPY lp_ceEntry = new CEActionCopy;
  *lp_ceEntry = *this;
  return lp_ceEntry;
}

BOOL CEActionCopy::StartAction()
{
  BOOL l_boolResult = TRUE;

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
            l_boolResult = FALSE;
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
        l_boolResult = FALSE;
        CString l_csTemp, l_csMessage, l_csName;
        Core()->GetLanguage()->GetString( 0, 0x30, &l_csTemp );
        lp_ceItemRoot->GetPath( &l_csName );
        l_csMessage.Format( l_csTemp, l_csName );
        Core()->GetMessages()->AddMessage( l_csMessage, MICON_ERROR );
      }
    }
  }

  if ( l_boolResult )
  {
    UpdateValues( &l_stCurrentFileTime );
  }

  return l_boolResult;
}

BOOL CEActionCopy::Edit( DWORD )
{
  BOOL l_boolResult = FALSE;
  CEActionCopyDlg l_mfcDialog( this );
  if ( l_mfcDialog.DoModal() == IDOK )
  {
    l_boolResult = TRUE;
  }
  return l_boolResult;
}
