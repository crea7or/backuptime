// Document modified at : Wednesday, February 07, 2007 11:01:18 AM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once
#include "checked_conversion.h"

#include "item_root.h"

class ItemsContainer
{
public:
  ItemsContainer();
  virtual ~ItemsContainer();

  DWORD64 GetFilesSize();
  DWORD64 GetTypesCount( const TYPE_ITEM entryType );
  DWORD64 GetMostHighSize();
  void AddFolder( LPFOLDER, BOOL l_boolEnum = TRUE, bool useGitIgnore = false, const Job* job = NULL );
  void AddFoldersContainer( LPFOLDERSCONTAINER containerPtr, BOOL l_boolEnum = TRUE, bool useGitIgnore = false, const Job* job = NULL );
  // Logs what each folder enumeration found, left out and could not read; FALSE when
  // a folder could not be used at all (its .gitignore rules could not be read)
  BOOL ReportErrors();

  LPITEMROOT GetAt( const int l_intIndex )
  {
    return m_caRootFolders.GetAt( l_intIndex );
  }

  int GetSize()
  {
    return checked_conversion::Count<int>(m_caRootFolders.GetSize());
  }

protected:

  CEOArray < LPITEMROOT > m_caRootFolders;

};

typedef ItemsContainer* LPITEMSCONTAINER;
