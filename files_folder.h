// Document modified at : Thursday, May 13, 2010 9:13:01 PM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "entry.h"
#include "filters_container.h"

class FilesFolder : public Entry, public backup::engine::FolderSource {
 public:

  FilesFolder(LPCWSTR name = NULL);
  ~FilesFolder() override;

  BOOL Edit(DWORD value = 0) override;

  EntryPointer GetNewCopy() override;

  BOOL GetListDispInfo(LVITEM* list_item) override;
  int GetImage() override;

  FiltersContainerPointer GetFilters();

  LPCWSTR Path() override {
    return GetAlias();
  }

  BOOL ContentOnly() override {
    return GetContent();
  }

  BOOL Recursive() override {
    return GetSubFolders();
  }

  backup::engine::SelectionFilter* Filter() override {
    return GetFilters();
  }

  void Calculate();

  void SetContent(const BOOL content);
  BOOL GetContent();
  void SetSubFolders(const BOOL sub_folders);
  BOOL GetSubFolders();

  bool Save(picojson::object& entry_object) override;
  bool Load(picojson::object& entry_object) override;

 protected:

  FiltersContainer filters_;
  DWORD64 size_;
  DWORD64 folders_;
  DWORD64 files_;
  BOOL content_only_;
  BOOL sub_folders_;
};

using FilesFolderPointer = FilesFolder*;
