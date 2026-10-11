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
