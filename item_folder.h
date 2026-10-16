// Document modified at : Sunday, May 09, 2010 4:31:25 AM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "item.h"

class ItemFolder : public Item {
 public:

  ItemFolder(ItemFolder* parent_item_folder = NULL);
  ~ItemFolder() override;

  virtual BOOL CreateLocaly(LPCWSTR folder_name);
  BOOL RemoveLocaly(BOOL remove_read_only, backup::engine::Transfer* action_delete) override;
  BOOL ActionCopy(ItemRoot* item_root, backup::engine::Transfer* action) override;

  BOOL ActionZip(const ArchivePointer /*lp_ce7ZipFile*/, backup::engine::Transfer* /*lp_ceAction*/) override {
    return TRUE;
  }

  BOOL EnumLocalFolder(BOOL enumerate_sub_folders = TRUE);

 protected:

  ItemFolder* GetRoot();

  virtual BOOL AddItem(const ItemPointer item);
};

using ItemFolderPointer = ItemFolder*;
