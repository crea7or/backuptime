#include "stdafx.h"

#include "../engine/file_actions.h"
#include "../items_container.h"

backup::engine::Folders NativeFolders(FoldersContainer* folders) {
  backup::engine::Folders result;
  for (int i = 0; i < folders->GetEntriesCount(); ++i) {
    auto* folder = dynamic_cast<FilesFolder*>(folders->GetEntry(i));
    if (!folder)
      return {};
    result.push_back(folder);
  }
  return result;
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
