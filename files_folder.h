// Document modified at : Thursday, May 13, 2010 9:13:01 PM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "entry.h"
#include "filters_container.h"

class FilesFolder : public Entry, public backup::engine::FolderSource {
 public:

  FilesFolder(LPCWSTR lp_strName = NULL);
  virtual ~FilesFolder();

  virtual BOOL Edit(DWORD l_dwordValue = 0);

  LPENTRY GetNewCopy();

  virtual BOOL GetListDispInfo(LVITEM* listItemPtr);
  virtual int GetImage();

  LPFILTERSCONTAINER GetFilters();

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

  void SetContent(const BOOL l_boolContent);
  BOOL GetContent();
  void SetSubFolders(const BOOL l_boolSubFolders);
  BOOL GetSubFolders();

  virtual bool Save(picojson::object& entryObject);
  virtual bool Load(picojson::object& entryObject);

 protected:

  FiltersContainer m_ceFilters;
  DWORD64 m_dword64Size;
  DWORD64 m_dword64Folders;
  DWORD64 m_dword64Files;
  BOOL m_boolContentOnly;
  BOOL m_boolSubFolders;
};

typedef FilesFolder* LPFOLDER;
