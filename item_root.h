// Document modified at : Sunday, May 09, 2010 1:57:43 AM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include <map>
#include <memory>
#include <string>
#include <vector>

#include "item_folder.h"

class ItemRoot : public ItemFolder {
 public:

  ItemRoot(backup::engine::FolderSource* folder = NULL);
  ~ItemRoot() override;

  void GetMostHighSize(DWORD64* size_output) override;
  DWORD64 GetSize() override;
  BOOL RemoveItemsLocaly(const ItemType entry_type, BOOL remove_read_only, backup::engine::Transfer* action_delete);
  DWORD64 GetTypesCount(const ItemType entry_type);

  BOOL SetUp(backup::engine::FolderSource* folder, BOOL enumerate = TRUE);

  BOOL IsReady() const {
    return ready_;
  }

  const std::wstring& GetSelectedPath() const {
    return selected_path_;
  }

  BOOL LockDirectory(LPCWSTR path);
  void UnlockDirectory(LPCWSTR path);
  BOOL CreateLocaly(LPCWSTR folder_name) override;
  BOOL ActionZip(const ArchivePointer archive, backup::engine::Transfer* action) override;
  BOOL ActionCopy(ItemRoot* item_root, backup::engine::Transfer* action) override;

  backup::engine::SelectionFilter* GetFilters();

 protected:

  backup::engine::FolderSource* GetOwner() {
    return owner_folder_;
  };

  BOOL AddItem(const ItemPointer observed_item) override {
    std::unique_ptr<Item> item(observed_item);
    items_.push_back(std::move(item));
    return TRUE;
  };

  void RemoveAll() {
    items_.clear();
  };

  std::vector<std::unique_ptr<Item>> items_;
  backup::engine::FolderSource* owner_folder_;
  BOOL ready_ = FALSE;
  std::wstring selected_path_;
  std::map<std::wstring, HANDLE> locked_directories_;
};

using ItemRootPointer = ItemRoot*;
