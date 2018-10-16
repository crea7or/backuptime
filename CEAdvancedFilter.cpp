// Document modified at : Wednesday, May 05, 2010 11:44:39 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CEAdvancedFilter.cpp: implementation of the CEAdvancedFilter class.
#include "stdafx.h"
#include "CEAdvancedFilter.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

#define ADVANCED_FILTER_VERSION 0

CEAdvancedFilter::CEAdvancedFilter()
{
  m_boolOnlyNewAndModified = FALSE;

  m_dwordCopyFullSourceEveryValue = 0;
  m_dwordCopyFullSourceEveryType = 0;

  // internals
  m_stTimeOfLastBackup.dwHighDateTime = 0;
  m_stTimeOfLastBackup.dwLowDateTime = 0;
  m_dwordBackupsSinceFullSource = 0;

  // local, isn't storable
  m_boolNextFullBackup = FALSE;
}

CEAdvancedFilter::~CEAdvancedFilter()
{}

CEAdvancedFilter::CEAdvancedFilter( const CEAdvancedFilter &actionObject ) // copy
{
  *this = actionObject;
}

CEAdvancedFilter& CEAdvancedFilter::operator=( const CEAdvancedFilter & actionObject )
{
  m_dwordCopyFullSourceEveryValue = actionObject.m_dwordCopyFullSourceEveryValue;
  m_dwordCopyFullSourceEveryType = actionObject.m_dwordCopyFullSourceEveryType;

  m_dwordBackupsSinceFullSource = actionObject.m_dwordBackupsSinceFullSource;
  m_boolOnlyNewAndModified = actionObject.m_boolOnlyNewAndModified;
  m_stTimeOfLastBackup = actionObject.m_stTimeOfLastBackup;

  mp_ceAdvancedFilterParentCopy = LPADVANCEDFILTER( &actionObject );

  return *this;
}

BOOL CEAdvancedFilter::Serialize( CArchive* lp_mfcArchive )
{
  BOOL l_boolResult = TRUE;

  BYTE m_byteVersion = ADVANCED_FILTER_VERSION;

  if ( lp_mfcArchive->IsStoring())
  {
    *lp_mfcArchive << m_byteVersion;
    *lp_mfcArchive << m_boolOnlyNewAndModified;
    *lp_mfcArchive << m_dwordCopyFullSourceEveryValue;
    *lp_mfcArchive << m_dwordCopyFullSourceEveryType;
    *lp_mfcArchive << m_dwordBackupsSinceFullSource;
    lp_mfcArchive->Write( &m_stTimeOfLastBackup, sizeof( m_stTimeOfLastBackup ));
  }
  else
  {
    *lp_mfcArchive >> m_byteVersion;
    *lp_mfcArchive >> m_boolOnlyNewAndModified;
    *lp_mfcArchive >> m_dwordCopyFullSourceEveryValue;
    *lp_mfcArchive >> m_dwordCopyFullSourceEveryType;
    *lp_mfcArchive >> m_dwordBackupsSinceFullSource;
    lp_mfcArchive->Read( &m_stTimeOfLastBackup, sizeof( m_stTimeOfLastBackup ));
  }

  m_byteVersion = ADVANCED_FILTER_VERSION;

  return l_boolResult;
}

bool CEAdvancedFilter::Save( picojson::object& entryObject )
{
  entryObject[ "only_new_and_modified" ] = picojson::value( m_boolOnlyNewAndModified ? true : false );
  entryObject[ "copy_full_source_every_value" ] = picojson::value( ( int64_t )m_dwordCopyFullSourceEveryValue );
  entryObject[ "copy_full_source_every_type" ] = picojson::value( ( int64_t )m_dwordCopyFullSourceEveryType );
  entryObject[ "backups_since_full_source" ] = picojson::value( ( int64_t )m_dwordBackupsSinceFullSource );

  uint64_t fileTime = ( uint64_t )m_stTimeOfLastBackup.dwHighDateTime << 32 || m_stTimeOfLastBackup.dwLowDateTime;
  entryObject[ "time_of_last_backup" ] = picojson::value(( int64_t )fileTime );

  return true;
}

bool CEAdvancedFilter::Load( picojson::object& entryObject )
{
  m_boolOnlyNewAndModified = ( BOOL )picojson::getBool( entryObject, "only_new_and_modified", false );
  m_dwordCopyFullSourceEveryValue = ( DWORD )picojson::getInt64( entryObject, "copy_full_source_every_value", 0 );
  m_dwordCopyFullSourceEveryType = ( DWORD )picojson::getInt64( entryObject, "copy_full_source_every_type", 0 );
  m_dwordBackupsSinceFullSource = ( DWORD )picojson::getInt64( entryObject, "backups_since_full_source", 0 );

  uint64_t fileTime = ( uint64_t )picojson::getInt64( entryObject, "time_of_last_backup", 0 );
  m_stTimeOfLastBackup.dwHighDateTime = ( DWORD )( fileTime >> 32 );
  m_stTimeOfLastBackup.dwLowDateTime = ( DWORD )( fileTime & 0xFFFFFFFF );

  return true;
}

void CEAdvancedFilter::CalculateFullBackup( FILETIME* lp_stCurrentFileTime )
{
  DWORD l_dwordFullBackUpSeconds = 0;
  // precalculate time of next backup
  m_boolNextFullBackup = FALSE;
  if ( m_dwordCopyFullSourceEveryValue != 0 )
  {
    switch ( m_dwordCopyFullSourceEveryType )
    {
      case enTYPE_BACKUPS_COUNT:
        if ( m_dwordBackupsSinceFullSource >= m_dwordCopyFullSourceEveryValue )
        {
          m_boolNextFullBackup = TRUE;
        }
        break;
      case enTYPE_BACKUPS_MINUTES:
        l_dwordFullBackUpSeconds = 1 * 60 * m_dwordCopyFullSourceEveryValue;
        break;
      case enTYPE_BACKUPS_HOURS:
        l_dwordFullBackUpSeconds = 60 * 60 * m_dwordCopyFullSourceEveryValue;
        break;
      case enTYPE_BACKUPS_DAYS:
        l_dwordFullBackUpSeconds = 3600 * 60 * m_dwordCopyFullSourceEveryValue;
        break;
    }

    if ( l_dwordFullBackUpSeconds > 0 )
    {

      CTime l_mfcTimeOfNextBackup( m_stTimeOfLastBackup );
      CTimeSpan l_mfcTimeSpan( l_dwordFullBackUpSeconds );
      l_mfcTimeOfNextBackup = l_mfcTimeOfNextBackup + l_mfcTimeSpan;
      CTime l_mfcTimeNow( *lp_stCurrentFileTime );
      if ( l_mfcTimeOfNextBackup >= l_mfcTimeNow )
      {
        m_boolNextFullBackup = TRUE;
      }
    }
  }
  // precalculate time of next backup
}

void CEAdvancedFilter::UpdateValues( FILETIME* lp_stCurrentFileTime )
{
  m_stTimeOfLastBackup = *lp_stCurrentFileTime;
  if ( m_dwordCopyFullSourceEveryValue != 0 && m_dwordCopyFullSourceEveryType == enTYPE_BACKUPS_COUNT )
  {
    // full backups enabled
    if ( m_dwordCopyFullSourceEveryValue == m_dwordBackupsSinceFullSource )
    {
      m_dwordBackupsSinceFullSource = 0;
    }
    else
    {
      m_dwordBackupsSinceFullSource++;
    }
  }
  else
  {
    //full backups disabled
    m_dwordBackupsSinceFullSource = 0;
  }

  // few variables (time & cnt ) should be saved to the real copyaction!!!!!!!!!!!!!!!
  if ( mp_ceAdvancedFilterParentCopy != NULL )
  {
    mp_ceAdvancedFilterParentCopy->SetTimeOfLastBackup( &m_stTimeOfLastBackup );
    mp_ceAdvancedFilterParentCopy->SetBackupsSinceFullSource( m_dwordBackupsSinceFullSource );
  }
}