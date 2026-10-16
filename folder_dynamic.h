// Document modified at : Thursday, May 13, 2010 9:18:09 PM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "files_folder.h"

class FolderDynamic : public FilesFolder {
 public:

  FolderDynamic();
  ~FolderDynamic() override;

  int GetImage() override;
  BOOL Edit(DWORD value = 0) override;

  EntryPointer GetNewCopy() override;
  LPCWSTR GetAlias() override;
  LPCWSTR GetConfiguration();
  void SetConfiguration(LPCWSTR config);

  bool Save(picojson::object& entry_object) override;
  bool Load(picojson::object& entry_object) override;

 protected:

  virtual CTime CurrentTime() const;

  CString configuration_;
};

using FolderDynamicPointer = FolderDynamic*;
