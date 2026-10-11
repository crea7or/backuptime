// Document modified at : Sunday, May 09, 2010 1:57:43 AM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include <memory>
#include <vector>

#include "item_folder.h"

class ItemRoot : public ItemFolder
{
public:
  ItemRoot( LPFOLDER lp_ceFolder = NULL );
  virtual ~ItemRoot();

  virtual void GetMostHighSize( DWORD64* lp_dword64size );
  virtual DWORD64 GetSize();
  BOOL RemoveItemsLocaly( const TYPE_ITEM entryType, BOOL l_boolRemoveReadOnly, ActionDelete* lp_ceActionDelete );
  DWORD64 GetTypesCount( const TYPE_ITEM entryType );

  void SetUp( LPFOLDER lp_ceFolder, BOOL l_boolEnumerate = TRUE );
  virtual BOOL CreateLocaly( LPCWSTR lp_strFolderName );
  virtual BOOL ActionZip( const LP7ZIP lp_ce7ZipFile, LPACTION7ZIP lp_ceAction );
  virtual BOOL ActionCopy( ItemRoot* itemRootPtr, LPACTIONCOPY lp_ceAction );

  LPFILTERSCONTAINER GetFilters();

protected:

  LPFOLDER GetOwner()
  {
    return mp_ceOwnerFolder;
  };

  virtual BOOL AddItem( const LPITEM itemPtr )
  {
    std::unique_ptr<Item> item(itemPtr);
    items_.push_back(std::move(item));
    return TRUE;
  };

  void RemoveAll()
  {
    items_.clear();
  };

  std::vector<std::unique_ptr<Item>> items_;
  LPFOLDER mp_ceOwnerFolder;
};

typedef ItemRoot* LPITEMROOT;
