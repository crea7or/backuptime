// Document modified at : Friday, March 19, 2010 2:19:13 AM , by user : Pavel Sokolov , from computer : CREA7OR
#include "engine/stdafx.h"

#include "items_container.h"

#include "7zip/CE7Zip.h"

ItemsContainer::ItemsContainer() {
}

ItemsContainer::~ItemsContainer() {
}

DWORD64 ItemsContainer::GetFilesSize() {
  DWORD64 size = 0;
  int count = GetSize();
  for (int cnt = 0; cnt < count; cnt++) {
    size += root_folders_[cnt]->GetSize();
  }
  return size;
}

DWORD64 ItemsContainer::GetMostHighSize() {
  DWORD64 size = 0;
  int count = GetSize();
  for (int cnt = 0; cnt < count; cnt++) {
    root_folders_[cnt]->GetMostHighSize(&size);
  }
  return size;
}

DWORD64 ItemsContainer::GetTypesCount(const ItemType entry_type) {
  DWORD64 count_output = 0;
  int count = GetSize();
  for (int cnt = 0; cnt < count; cnt++) {
    count_output += root_folders_[cnt]->GetTypesCount(entry_type);
  }
  return count_output;
}

BOOL ItemsContainer::AddFolder(backup::engine::FolderSource* folder, BOOL enumerate) {
  std::unique_ptr<ItemRoot> item(new ItemRoot);
  ItemRoot* item_root = item.get();
  root_folders_.push_back(std::move(item));
  return item_root->SetUp(folder, enumerate);
}

BOOL ItemsContainer::ValidateDestinations(ItemsContainer* targets) {
  for (int i = 0; i < GetSize(); ++i) {
    ItemRoot* source = GetAt(i);
    const std::wstring& selected = source->GetSelectedPath();
    const DWORD attributes = GetFileAttributes(selected.c_str());
    if (attributes == INVALID_FILE_ATTRIBUTES) {
      return false;
    }
    for (int j = 0; j < targets->GetSize(); ++j) {
      ItemRoot* target = targets->GetAt(j);
      std::wstring destination, source_name, target_name;
      if (!file_ops::OrdinaryPath(target->GetName(), &destination) || !file_ops::ResolveGuarded(destination, target, &target_name)) {
        return false;
      }
      if (attributes & FILE_ATTRIBUTE_DIRECTORY) {
        if (!file_ops::ResolveGuarded(selected, source, &source_name) || !file_ops::DisjointDirectories(selected, destination) ||
            file_ops::Within(source_name, target_name) || file_ops::Within(target_name, source_name)) {
          return false;
        }
      } else {
        std::wstring parent;
        BY_HANDLE_FILE_INFORMATION source_parent = {}, target_parent = {};
        if (!file_ops::Parent(selected, &parent) || !file_ops::ResolveGuarded(parent, source, &source_name) ||
            !file_ops::ReadIdentity(parent, &source_parent)) {
          return false;
        }
        // A selected file maps to its own name in the target. Equal parent
        // identities include aliases which would replace that source name.
        if (source_name == target_name ||
            (file_ops::ReadIdentity(destination, &target_parent) && file_ops::SameFile(source_parent, target_parent))) {
          return false;
        }
      }
    }
  }
  return true;
}
