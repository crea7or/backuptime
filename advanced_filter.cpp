// Document modified at : Wednesday, May 05, 2010 11:44:39 PM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"
#include "advanced_filter.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

#define ADVANCED_FILTER_VERSION 0

AdvancedFilter::AdvancedFilter()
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

  // set only for copies made to run; UpdateValues writes progress back through it
  mp_ceAdvancedFilterParentCopy = NULL;
}

AdvancedFilter::~AdvancedFilter()
{}

AdvancedFilter::AdvancedFilter( const AdvancedFilter &actionObject ) // copy
{
  *this = actionObject;
}

AdvancedFilter& AdvancedFilter::operator=( const AdvancedFilter & actionObject )
{
  m_dwordCopyFullSourceEveryValue = actionObject.m_dwordCopyFullSourceEveryValue;
  m_dwordCopyFullSourceEveryType = actionObject.m_dwordCopyFullSourceEveryType;

  m_dwordBackupsSinceFullSource = actionObject.m_dwordBackupsSinceFullSource;
  m_boolOnlyNewAndModified = actionObject.m_boolOnlyNewAndModified;
  m_stTimeOfLastBackup = actionObject.m_stTimeOfLastBackup;

  mp_ceAdvancedFilterParentCopy = LPADVANCEDFILTER( &actionObject );

  return *this;
}

bool AdvancedFilter::Save( picojson::object& entryObject )
{
  entryObject[ "only_new_and_modified" ] = picojson::value( m_boolOnlyNewAndModified ? true : false );
  entryObject[ "copy_full_source_every_value" ] = picojson::value(( int64_t )m_dwordCopyFullSourceEveryValue );
  entryObject[ "copy_full_source_every_type" ] = picojson::value(( int64_t )m_dwordCopyFullSourceEveryType );
  entryObject[ "backups_since_full_source" ] = picojson::value(( int64_t )m_dwordBackupsSinceFullSource );

  uint64_t fileTime = ( uint64_t )m_stTimeOfLastBackup.dwHighDateTime << 32 | m_stTimeOfLastBackup.dwLowDateTime;
  entryObject[ "time_of_last_backup" ] = picojson::value(( int64_t )fileTime );

  return true;
}

bool AdvancedFilter::Load( picojson::object& entryObject )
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

void AdvancedFilter::CalculateFullBackup( FILETIME* lp_stCurrentFileTime )
{
  uint64_t l_uint64FullBackUpSeconds = 0;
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
        l_uint64FullBackUpSeconds = 60ull * m_dwordCopyFullSourceEveryValue;
        break;
      case enTYPE_BACKUPS_HOURS:
        l_uint64FullBackUpSeconds = 3600ull * m_dwordCopyFullSourceEveryValue;
        break;
      case enTYPE_BACKUPS_DAYS:
        l_uint64FullBackUpSeconds = 24ull * 3600 * m_dwordCopyFullSourceEveryValue;
        break;
    }

    if ( l_uint64FullBackUpSeconds > 0 )
    {
      // FILETIME arithmetic: CTime rejects the never-backed-up time of 1601
      const uint64_t last = ( uint64_t )m_stTimeOfLastBackup.dwHighDateTime << 32 | m_stTimeOfLastBackup.dwLowDateTime;
      const uint64_t now = ( uint64_t )lp_stCurrentFileTime->dwHighDateTime << 32 | lp_stCurrentFileTime->dwLowDateTime;
      const uint64_t interval = l_uint64FullBackUpSeconds * 10000000ull;
      // a full copy is due once the interval since the last backup has passed
      if ( now >= last && now - last >= interval )
      {
        m_boolNextFullBackup = TRUE;
      }
    }
  }
  // precalculate time of next backup
}

void AdvancedFilter::UpdateValues( FILETIME* lp_stCurrentFileTime )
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
