// Document modified at : Wednesday, February 07, 2007 11:01:18 AM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include <memory>
#include <vector>

#include "item_root.h"

class FoldersContainer;

class ItemsContainer {
 public:

  ItemsContainer();
  virtual ~ItemsContainer();

  BOOL ValidateDestinations(ItemsContainer* targets);
  DWORD64 GetFilesSize();
  DWORD64 GetTypesCount(const TYPE_ITEM entryType);
  DWORD64 GetMostHighSize();
  BOOL AddFolder(backup::engine::FolderSource*, BOOL l_boolEnum = TRUE);
  BOOL AddFoldersContainer(FoldersContainer* containerPtr, BOOL l_boolEnum = TRUE);

  LPITEMROOT GetAt(const int l_intIndex) {
    return root_folders_.at(l_intIndex).get();
  }

  int GetSize() {
    return static_cast<int>(root_folders_.size());
  }

 protected:

  std::vector<std::unique_ptr<ItemRoot>> root_folders_;
};

typedef ItemsContainer* LPITEMSCONTAINER;
