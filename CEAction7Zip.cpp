// Document modified at : Tuesday, May 04, 2010 3:19:58 AM , by user : Pavel Sokolov , from computer : CREA7OR
// CEAction7Zip.cpp: implementation of the CEAction7Zip class.
#include "stdafx.h"
#include "CEAction7Zip.h"
#include "CEAction7ZipDlg.h"
#include "CEItemsContainer.h"
#include "7zip/CE7Zip.h"


#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

//  0 - initial
//  1 - added differential copy
#define ACTION_7ZIP_VERSION 1

CEAction7Zip::CEAction7Zip() : CEAction( TYPE_ACTION_7ZIP )
{
  m_byteVersion = ACTION_7ZIP_VERSION;
  mp_ceParentCopy = NULL;
}

CEAction7Zip::~CEAction7Zip()
{}

CEAction7Zip::CEAction7Zip( const CEAction7Zip &actionObject ) // copy
{
  *this = actionObject;
}

CEAction7Zip& CEAction7Zip::operator=( const CEAction7Zip & actionObject )
{
  CEEntry::operator =( actionObject );
  CEAdvancedFilter::operator =( actionObject );

  m_ceSourceFolders = actionObject.m_ceSourceFolders;
  m_ceDestinationFolders = actionObject.m_ceDestinationFolders;
  mp_ceParentCopy = LPACTION7ZIP( &actionObject );

  return *this;
}

BOOL CEAction7Zip::Serialize( CArchive* lp_mfcArchive )
{
  BOOL l_boolResult = TRUE;
  l_boolResult = CEEntry::Serialize( lp_mfcArchive );

  if ( l_boolResult && m_byteVersion > 0 )
  {
    l_boolResult = CEAdvancedFilter::Serialize( lp_mfcArchive );
  }

  if ( l_boolResult )
  {
    m_ceSourceFolders.Serialize( lp_mfcArchive );
    m_ceDestinationFolders.Serialize( lp_mfcArchive );
  }

  m_byteVersion = ACTION_7ZIP_VERSION;

  return l_boolResult;
}

bool CEAction7Zip::Save( picojson::object& entryObject )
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

bool CEAction7Zip::Load( picojson::object& entryObject )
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

LPENTRY CEAction7Zip::GetNewCopy()
{
  LPACTION7ZIP lp_ceEntry = new CEAction7Zip;
  *lp_ceEntry = *this;
  return lp_ceEntry;
}

BOOL CEAction7Zip::StartAction()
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
  CString l_csName;
  CTime l_mfcTime;
  l_mfcTime = CTime::GetCurrentTime();
  l_csName = l_mfcTime.Format( m_csInfo );
  CEFile::ReplaceBadSymbols( &l_csName );
  if ( l_csName.IsEmpty())
  {
    l_csName = _T( "Untitled" );
  }
  l_csName += _T( ".7z" );

  LPITEMROOT lp_ceItemRoot;
  int l_intRootsCount = l_ceItemsContainerDst.GetSize();
  int l_intSrcCount = l_ceItemsContainerSrc.GetSize();

  CE7Zip l_ce7ZipFile;

  CString l_csZipName, l_csTemp, l_csError;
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

        l_csZipName.Empty();
        lp_ceItemRoot->GetPath( &l_csZipName );
        CEHelper::CompleteSlash( &l_csZipName );
        l_csZipName += l_csName;
        l_ce7ZipFile.SetArchiveName( l_csZipName );

        for ( int l_intCnt = 0; l_intCnt < l_intSrcCount; l_intCnt++ )
        {
          if ( !l_ceItemsContainerSrc.GetAt( l_intCnt )->ActionZip( &l_ce7ZipFile, this ))
          {
            l_boolResult = FALSE;
          }
        }

        if ( l_ce7ZipFile.CloseArhive( l_csZipName ) == FALSE )
        {
          Core()->GetLanguage()->GetString( 0x00, 0x17, &l_csTemp );
          l_csError.Format( l_csTemp, l_csZipName );
          Core()->GetMessages()->AddMessage( l_csError, MICON_ERROR );
          l_boolResult = FALSE;
          break;
        }
        else
        {
          CString l_csTemp, l_csMessage, l_csSizeFiles, l_csSizeArchive;
          Core()->GetLanguage()->GetString( 0, 0x32, &l_csTemp );
          CEHelper::MakeBytesSizeString( &l_csSizeFiles, m_dword64CopiedSize );

          DWORD64 l_dword64SizeFile = 0;
          CEFile::GetLength( l_csZipName, &l_dword64SizeFile );
          CEHelper::MakeBytesSizeString( &l_csSizeArchive, l_dword64SizeFile );

          l_csMessage.Format( l_csTemp, l_csZipName, m_dword64CopiedFiles, m_dword64NotCopiedFiles );
          l_csMessage += _T( " " ) + l_csSizeFiles;

          Core()->GetLanguage()->GetString( 0, 0x33, &l_csTemp );
          l_csSizeFiles.Format( l_csTemp, l_csSizeArchive );
          l_csMessage += l_csSizeFiles;

          Core()->GetMessages()->AddMessage( l_csMessage, MICON_INFO );
        }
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

BOOL CEAction7Zip::Edit( DWORD )
{
  BOOL l_boolResult = FALSE;
  CEAction7ZipDlg l_mfcDialog( this );
  if ( l_mfcDialog.DoModal() == IDOK )
  {
    l_boolResult = TRUE;
  }
  return l_boolResult;
}
