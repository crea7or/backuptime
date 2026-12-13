// Document modified at : Tuesday, May 04, 2010 3:19:58 AM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"
#include "job.h"
#include "logging.h"
#include "time_utils.h"
#include "action_7zip.h"
#include "action_7zip_dialog.h"
#include "items_container.h"
#include "7zip/seven_zip_archive.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

Action7zip::Action7zip() : Action( TYPE_ACTION_7ZIP )
{
  mp_ceParentCopy = NULL;
}

Action7zip::~Action7zip()
{}

Action7zip::Action7zip( const Action7zip& actionObject ) // copy
{
  *this = actionObject;
}

Action7zip& Action7zip::operator=( const Action7zip& actionObject )
{
  Entry::operator =( actionObject );
  AdvancedFilter::operator =( actionObject );

  m_ceSourceFolders = actionObject.m_ceSourceFolders;
  m_ceDestinationFolders = actionObject.m_ceDestinationFolders;
  mp_ceParentCopy = LPACTION7ZIP( &actionObject );

  return *this;
}

bool Action7zip::Save( picojson::object& entryObject )
{
  Action::Save( entryObject );
  AdvancedFilter::Save( entryObject );

  m_ceSourceFolders.Save( entryObject,  "source_folders" );
  m_ceDestinationFolders.Save( entryObject, "destination_folders" );

  return true;
}

bool Action7zip::Load( picojson::object& entryObject )
{
  Action::Load( entryObject );
  AdvancedFilter::Load( entryObject );

  m_ceSourceFolders.Load( entryObject, "source_folders" );
  m_ceDestinationFolders.Load( entryObject,"destination_folders" );

  return true;
}

LPENTRY Action7zip::GetNewCopy()
{
  LPACTION7ZIP entryPtr = new Action7zip;
  *entryPtr = *this;
  return entryPtr;
}

BOOL Action7zip::StartAction( const Job* jobPtr )
{
  BOOL result = TRUE;

  // time of the last backup
  FILETIME l_stCurrentFileTime;
  GetSystemTimeAsFileTime( &l_stCurrentFileTime );
  // time of the last backup

  // precalculate time of next backup
  CalculateFullBackup( &l_stCurrentFileTime );
  // precalculate time of next backup

  Logging::Info( L"Archive started. Name pattern: %s, only new and modified files: %s.", info.GetString(),
                 Logging::YesNo( GetOptionOnlyNewAndModified()));
  GetSourceFolders()->LogFolders( L"Archive from" );
  GetDestinationFolders()->LogFolders( L"Archive to" );

  ItemsContainer sourceItems;
  ItemsContainer destinationItems;
  sourceItems.AddFoldersContainer( GetSourceFolders(), TRUE, true, jobPtr );
  destinationItems.AddFoldersContainer( GetDestinationFolders(), FALSE, false, jobPtr );
  if ( jobPtr && jobPtr->IsStopRequested() )
  {
    return FALSE;
  }
  if ( !sourceItems.ReportErrors())
  {
    result = FALSE;
  }
  CString l_csName;
  CTime l_mfcTime;
  l_mfcTime = CTime::GetCurrentTime();
  l_csName = TimeUtils::FormatTime( l_mfcTime, info );
  CEFile::ReplaceBadSymbols( &l_csName );
  if ( l_csName.IsEmpty())
  {
    l_csName = _T( "Untitled" );
  }
  l_csName += _T( ".7z" );

  LPITEMROOT itemRootPtr;
  int dstCount = destinationItems.GetSize();
  int l_intSrcCount = sourceItems.GetSize();

  CString archivePath, l_csTemp, l_csError;
  for ( int l_intInd = 0; l_intInd < dstCount; l_intInd++ )
  {
    if ( jobPtr && jobPtr->IsStopRequested() )
    {
      return FALSE;
    }
    itemRootPtr = destinationItems.GetAt( l_intInd );
    // CreateLocaly reports its own error; a destination that cannot be created is a failed run
    if ( !itemRootPtr->CreateLocaly( itemRootPtr->GetName()))
    {
      result = FALSE;
    }
    else
    {
      if ( itemRootPtr->IsAccessible())
      {
        // a fresh archive per destination, it collects the files added for it
        CE7Zip archive7Zip;
        m_dword64CopiedFiles = 0;
        m_dword64NotCopiedFiles = 0;
        m_dword64CopiedSize = 0;

        archivePath.Empty();
        itemRootPtr->GetPath( &archivePath );
        CEHelper::CompleteSlash( &archivePath );
        archivePath += l_csName;
        archive7Zip.SetArchiveName( archivePath );

        for ( int cnt = 0; cnt < l_intSrcCount; cnt++ )
        {
          if ( !sourceItems.GetAt( cnt )->ActionZip( &archive7Zip, this ))
          {
            result = FALSE;
          }
        }

        if ( jobPtr && jobPtr->IsStopRequested() )
        {
          return FALSE;
        }
        if ( archive7Zip.CloseArhive( archivePath ) == FALSE )
        {
          Core()->GetLanguage()->GetString( 0x00, 0x17, &l_csTemp );
          l_csError.Format(l_csTemp.GetString(), archivePath.GetString());
          Core()->GetMessages()->AddMessage( l_csError, MICON_ERROR );
          // the remaining destinations still get their archives
          result = FALSE;
        }
        else
        {
          CString l_csMessage, l_csSizeFiles, l_csSizeArchive;
          Core()->GetLanguage()->GetString( 0, 0x32, &l_csTemp );
          CEHelper::MakeBytesSizeString( &l_csSizeFiles, m_dword64CopiedSize );

          DWORD64 l_dword64SizeFile = 0;
          CEFile::GetLength( archivePath, &l_dword64SizeFile );
          CEHelper::MakeBytesSizeString( &l_csSizeArchive, l_dword64SizeFile );

          l_csMessage.Format(
              l_csTemp.GetString(), archivePath.GetString(), m_dword64CopiedFiles, m_dword64NotCopiedFiles);
          l_csMessage += _T( " " ) + l_csSizeFiles;

          Core()->GetLanguage()->GetString( 0, 0x33, &l_csTemp );
          l_csSizeFiles.Format(l_csTemp.GetString(), l_csSizeArchive.GetString());
          l_csMessage += l_csSizeFiles;

          Core()->GetMessages()->AddMessage( l_csMessage, MICON_INFO );
        }
      }
      else
      {
        result = FALSE;
        // l_csName is the archive file name used for the next destinations, keep it
        CString l_csMessage, l_csPath;
        Core()->GetLanguage()->GetString( 0, 0x30, &l_csTemp );
        itemRootPtr->GetPath( &l_csPath );
        l_csMessage.Format(l_csTemp.GetString(), l_csPath.GetString());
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

BOOL Action7zip::Edit( DWORD )
{
  BOOL result = FALSE;
  Action7zipDialog l_mfcDialog( this );
  if ( l_mfcDialog.DoModal() == IDOK )
  {
    result = TRUE;
  }
  return result;
}
