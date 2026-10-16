// Document modified at : Sunday, May 09, 2010 4:31:25 AM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "item.h"

class ItemFolder : public Item {
 public:

  ItemFolder(ItemFolder* lp_ceParentItemFolder = NULL);
  virtual ~ItemFolder();

  virtual BOOL CreateLocaly(LPCWSTR lp_strFolderName);
  virtual BOOL RemoveLocaly(BOOL l_boolRemoveReadOnly, backup::engine::Transfer* lp_ceActionDelete);
  virtual BOOL ActionCopy(ItemRoot* itemRootPtr, backup::engine::Transfer* lp_ceAction);

  virtual BOOL ActionZip(const LP7ZIP /*lp_ce7ZipFile*/, backup::engine::Transfer* /*lp_ceAction*/) {
    return TRUE;
  }

  BOOL EnumLocalFolder(BOOL l_boolEnumerateSubFolders = TRUE);

 protected:

  ItemFolder* GetRoot();

  virtual BOOL AddItem(const LPITEM itemPtr);
};

typedef ItemFolder* LPITEMFOLDER;
