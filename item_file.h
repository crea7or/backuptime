// Document modified at : Sunday, May 09, 2010 4:29:08 PM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "action_7zip.h"
#include "action_copy.h"
#include "action_delete.h"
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

  virtual BOOL RemoveLocaly(BOOL l_boolRemoveReadOnly, LPACTIONDELETE lp_ceActionDelete);
  virtual BOOL ActionCopy(ItemRoot* itemRootPtr, LPACTIONCOPY lp_ceAction);
  virtual BOOL ActionZip(const LP7ZIP lp_ce7ZipFile, LPACTION7ZIP lp_ceAction);

 private:

  DWORD64 size_ = 0;
};

typedef ItemFile* LPITEMFILE;
