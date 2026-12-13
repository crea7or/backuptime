// Document modified at : Sunday, May 09, 2010 1:57:43 AM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "gitignore.h"
#include "item_folder.h"

class ItemRoot : public ItemFolder
{
public:
  ItemRoot( LPFOLDER lp_ceFolder = NULL );
  virtual ~ItemRoot();

  virtual void GetMostHighSize( DWORD64* lp_dword64size );
  virtual DWORD64 GetSize();
  BOOL RemoveItemsLocaly( const TYPE_ITEM entryType, BOOL l_boolRemoveReadOnly, ActionDelete* lp_ceActionDelete, const Job* jobPtr = NULL );
  DWORD64 GetTypesCount( const TYPE_ITEM entryType );

  // useGitIgnore: leave out what the folder's .gitignore files ignore, when the folder
  // has that option on
  void SetUp( LPFOLDER lp_ceFolder, BOOL l_boolEnumerate = TRUE, bool useGitIgnore = false, const Job* job = NULL );

  // Called by the folders while they enumerate. FALSE when a .gitignore could not be
  // read; the enumeration stops, the root is left empty and GetError says why.
  bool PrepareGitIgnore( LPCWSTR directory );
  bool IsGitIgnored( LPCWSTR path, bool directory ) const;

  // Empty unless the enumeration failed
  LPCWSTR GetError() const
  {
    return error;
  }

  // What one enumeration found and left out, for the log
  struct ScanStatistics
  {
    DWORD64 files = 0;
    DWORD64 folders = 0;
    DWORD64 bytes = 0;
    DWORD64 filtered = 0;      // left out by the folder's filters
    DWORD64 gitIgnored = 0;    // left out by .gitignore rules
    DWORD64 links = 0;         // folder links (junctions, symlinks) not followed
    DWORD64 unreadable = 0;    // folders that could not be listed
    std::vector<CString> unreadableExamples;  // the first few, with the reason
  };

  // the folder as the user selected it
  CString GetSourcePath()
  {
    return mp_ceOwnerFolder != NULL ? CString( mp_ceOwnerFolder->GetAlias()) : CString();
  }

  const ScanStatistics& GetStatistics() const
  {
    return statistics;
  }

  // used by the folders while they enumerate
  void CountFile( DWORD64 size )
  {
    ++statistics.files;
    statistics.bytes += size;
  }
  void CountFolder()
  {
    ++statistics.folders;
  }
  void CountFiltered( LPCWSTR path );
  void CountGitIgnored( LPCWSTR path );
  void CountLink( LPCWSTR path );
  void CountUnreadable( LPCWSTR path, DWORD error );
  virtual BOOL CreateLocaly( LPCWSTR lp_strFolderName );
  virtual BOOL ActionZip( const LP7ZIP lp_ce7ZipFile, LPACTION7ZIP lp_ceAction );
  virtual BOOL ActionCopy( ItemRoot* itemRootPtr, LPACTIONCOPY lp_ceAction );
  BOOL ActionCopy( ItemRoot* itemRootPtr, LPACTIONCOPY lp_ceAction, const Job* jobPtr );

  LPFILTERSCONTAINER GetFilters();

protected:

  LPFOLDER GetOwner()
  {
    return mp_ceOwnerFolder;
  };

  virtual BOOL AddItem( const LPITEM itemPtr )
  {
    m_caItems.Add( itemPtr );
    return TRUE;
  };

  void RemoveAll()
  {
    m_caItems.SelfRemoveAll();
  };

  CEOArray < LPITEM > m_caItems;
  LPFOLDER mp_ceOwnerFolder;
  GitIgnore gitIgnore;
  bool useGitIgnore = false;
  std::wstring gitIgnoreRoot;
  CString error;
  ScanStatistics statistics;
};

typedef ItemRoot* LPITEMROOT;
