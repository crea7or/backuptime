// Document modified at : Wednesday, May 05, 2010 11:44:17 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CEAdvancedFilter.h: interface for the CEAdvancedFilter class.
#pragma once

enum TYPE_FULL_BACKUPS_AFTER
{
  enTYPE_BACKUPS_COUNT = 0,
  enTYPE_BACKUPS_MINUTES = 1,
  enTYPE_BACKUPS_HOURS = 2,
  enTYPE_BACKUPS_DAYS = 3,
};

class CEAdvancedFilter
{
public:
  CEAdvancedFilter();
  virtual ~CEAdvancedFilter();

  CEAdvancedFilter& operator=( const CEAdvancedFilter& l_ceAdvancedFilter );
  CEAdvancedFilter( const CEAdvancedFilter &l_ceAdvancedFilter );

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

  virtual BOOL Serialize( CArchive* lp_mfcArchive );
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


  CEAdvancedFilter* mp_ceAdvancedFilterParentCopy;
};

typedef CEAdvancedFilter* LPADVANCEDFILTER;
