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

BOOL ItemsContainer::AddFoldersContainer(FoldersContainerPointer container, BOOL enumerate) {
  BOOL result = container->GetEntriesCount() > 0;
  EntryPointer entry;
  FilesFolderPointer folder;
  entry = container->GetFirstEntry();
  while (entry != NULL) {
    folder = dynamic_cast<FilesFolderPointer>(entry);
    if (folder != NULL) {
      if (!AddFolder(folder, enumerate)) {
        result = FALSE;
      }
    } else {
      result = FALSE;
    }
    entry = container->GetNextEntry();
  }
  return result;
}
