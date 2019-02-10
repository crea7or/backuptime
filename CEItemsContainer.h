// Document modified at : Wednesday, February 07, 2007 11:01:18 AM , by user : Pavel Sokolov , from computer : CREA7OR
// CEItemsContainer.h: interface for the CEItemsContainer class.
#pragma once

#include "CEItemRoot.h"

class CEItemsContainer
{
public:
  CEItemsContainer();
  virtual ~CEItemsContainer();

  DWORD64 GetFilesSize();
  DWORD64 GetTypesCount( const TYPE_ITEM entryType );
  DWORD64 GetMostHighSize();
  void AddFolder( LPFOLDER, BOOL l_boolEnum = TRUE );
  void AddFoldersContainer( LPFOLDERSCONTAINER lp_ceContainer, BOOL l_boolEnum = TRUE );

  LPITEMROOT GetAt( const int l_intIndex )
  {
    return m_caRootFolders.GetAt( l_intIndex );
  };
  int GetSize()
  {
    return m_caRootFolders.GetSize();
  };

protected:

  CEOArray < LPITEMROOT > m_caRootFolders;

};

typedef CEItemsContainer* LPITEMSCONTAINER;
