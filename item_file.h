// Document modified at : Sunday, May 09, 2010 4:29:08 PM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "item.h"

class ItemFile : public Item {
 public:

  ItemFile(ItemFolder* parent_item_folder = NULL);
  ~ItemFile() override;

  DWORD64 GetSize() override {
    return size_;
  }

  void SetSize(DWORD64 value) override {
    size_ = value;
  }

  BOOL RemoveLocaly(BOOL remove_read_only, backup::engine::Transfer* action_delete) override;
  BOOL ActionCopy(ItemRoot* item_root, backup::engine::Transfer* action) override;
  BOOL ActionZip(const ArchivePointer archive, backup::engine::Transfer* action) override;

 private:

  DWORD64 size_ = 0;
};

using ItemFilePointer = ItemFile*;
