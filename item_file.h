// Document modified at : Sunday, May 09, 2010 4:29:08 PM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "item.h"

class ItemFile : public Item {
 public:

  ItemFile(ItemFolder* lp_ceParentItemFolder = NULL);
  virtual ~ItemFile();

  DWORD64 GetSize() override {
    return size_;
  }

  void SetSize(DWORD64 value) override {
    size_ = value;
  }

  virtual BOOL RemoveLocaly(BOOL l_boolRemoveReadOnly, backup::engine::Transfer* lp_ceActionDelete);
  virtual BOOL ActionCopy(ItemRoot* itemRootPtr, backup::engine::Transfer* lp_ceAction);
  virtual BOOL ActionZip(const LP7ZIP lp_ce7ZipFile, backup::engine::Transfer* lp_ceAction);

 private:

  DWORD64 size_ = 0;
};

typedef ItemFile* LPITEMFILE;
