// Document modified at : Friday, March 19, 2010 2:19:13 AM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"

#include "items_container.h"

#include "7zip/CE7Zip.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

ItemsContainer::ItemsContainer() {
}

ItemsContainer::~ItemsContainer() {
}

DWORD64 ItemsContainer::GetFilesSize() {
  DWORD64 l_dword64Size = 0;
  int l_intCount = GetSize();
  for (int cnt = 0; cnt < l_intCount; cnt++) {
    l_dword64Size += root_folders_[cnt]->GetSize();
  }
  return l_dword64Size;
}

DWORD64 ItemsContainer::GetMostHighSize() {
  DWORD64 l_dword64Size = 0;
  int l_intCount = GetSize();
  for (int cnt = 0; cnt < l_intCount; cnt++) {
    root_folders_[cnt]->GetMostHighSize(&l_dword64Size);
  }
  return l_dword64Size;
}

DWORD64 ItemsContainer::GetTypesCount(const TYPE_ITEM entryType) {
  DWORD64 l_dword64Count = 0;
  int l_intCount = GetSize();
  for (int cnt = 0; cnt < l_intCount; cnt++) {
    l_dword64Count += root_folders_[cnt]->GetTypesCount(entryType);
  }
  return l_dword64Count;
}

BOOL ItemsContainer::AddFoldersContainer(LPFOLDERSCONTAINER containerPtr, BOOL l_boolEnum) {
  BOOL result = containerPtr->GetEntriesCount() > 0;
  LPENTRY entryPtr;
  LPFOLDER lp_ceFolder;
  entryPtr = containerPtr->GetFirstEntry();
  while (entryPtr != NULL) {
    lp_ceFolder = dynamic_cast<LPFOLDER>(entryPtr);
    if (lp_ceFolder != NULL) {
      if (!AddFolder(lp_ceFolder, l_boolEnum)) {
        result = FALSE;
      }
    } else {
      result = FALSE;
    }
    entryPtr = containerPtr->GetNextEntry();
  }
  return result;
}

BOOL ItemsContainer::AddFolder(LPFOLDER lp_ceFolder, BOOL l_boolEnum) {
  std::unique_ptr<ItemRoot> item(new ItemRoot);
  ItemRoot* itemRootPtr = item.get();
  root_folders_.push_back(std::move(item));
  return itemRootPtr->SetUp(lp_ceFolder, l_boolEnum);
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
