// Document modified at : Wednesday, May 05, 2010 11:44:17 PM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

enum TYPE_FULL_BACKUPS_AFTER
{
  enTYPE_BACKUPS_COUNT = 0,
  enTYPE_BACKUPS_MINUTES = 1,
  enTYPE_BACKUPS_HOURS = 2,
  enTYPE_BACKUPS_DAYS = 3,
};

// English unit of a full copy interval, for the log
inline LPCWSTR FullBackupUnitName( DWORD type )
{
  switch ( type )
  {
    case enTYPE_BACKUPS_COUNT:
      return L"backups";
    case enTYPE_BACKUPS_MINUTES:
      return L"minutes";
    case enTYPE_BACKUPS_HOURS:
      return L"hours";
    case enTYPE_BACKUPS_DAYS:
      return L"days";
  }
  return L"(unknown unit)";
}

class AdvancedFilter
{
public:
  AdvancedFilter();
  virtual ~AdvancedFilter();

  AdvancedFilter& operator=( const AdvancedFilter& l_ceAdvancedFilter );
  AdvancedFilter( const AdvancedFilter &l_ceAdvancedFilter );

  void SetOptionOnlyNewAndModified( const BOOL l_boolOnlyNewAndModified )
  {
    m_boolOnlyNewAndModified = l_boolOnlyNewAndModified;
  }
  void SetOptionCopyFullSourceEveryValue( const DWORD l_dwordCopyFullSourceEveryValue )
  {
    m_dwordCopyFullSourceEveryValue = l_dwordCopyFullSourceEveryValue;
  }
  void SetOptionCopyFullSourceEveryType( const DWORD l_dwordCopyFullSourceEveryType )
  {
    m_dwordCopyFullSourceEveryType = l_dwordCopyFullSourceEveryType;
  }

  BOOL GetOptionOnlyNewAndModified()
  {
    return m_boolOnlyNewAndModified;
  }
  DWORD GetOptionCopyFullSourceEveryValue()
  {
    return m_dwordCopyFullSourceEveryValue;
  }
  DWORD GetOptionCopyFullSourceEveryType()
  {
    return m_dwordCopyFullSourceEveryType;
  }

  DWORD GetBackupsSinceFullSource()
  {
    return m_dwordBackupsSinceFullSource;
  }

  FILETIME* GetTimeOfLastBackUpPtr()
  {
    return &m_stTimeOfLastBackup;
  }

  void CalculateFullBackup( FILETIME* lp_stCurrentFileTime );
  void UpdateValues( FILETIME* lp_stCurrentFileTime );

  BOOL DoFullBackup()
  {
    return m_boolNextFullBackup;
  }

  void SetTimeOfLastBackup( FILETIME* lp_stFileTime )
  {
    m_stTimeOfLastBackup = *lp_stFileTime;
  }

  void SetBackupsSinceFullSource( DWORD l_dwordCount )
  {
    m_dwordBackupsSinceFullSource = l_dwordCount;
  }

  DWORD GetBackupsSinceFullSource() const
  {
    return m_dwordBackupsSinceFullSource;
  }

  // A job works on copies; it hands their progress back itself instead of writing
  // through this pointer into an original that may be gone by then.
  void DetachParentCopy()
  {
    mp_ceAdvancedFilterParentCopy = NULL;
  }

  virtual bool Save( picojson::object& entryObject );
  virtual bool Load( picojson::object& entryObject );

protected:

  BOOL m_boolOnlyNewAndModified;
  DWORD m_dwordCopyFullSourceEveryValue;
  DWORD m_dwordCopyFullSourceEveryType;
  DWORD m_dwordBackupsSinceFullSource;
  FILETIME m_stTimeOfLastBackup;

  // local, precalculated value
  BOOL m_boolNextFullBackup;


  AdvancedFilter* mp_ceAdvancedFilterParentCopy;
};

typedef AdvancedFilter* LPADVANCEDFILTER;
