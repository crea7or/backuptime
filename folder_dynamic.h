// Document modified at : Thursday, May 13, 2010 9:18:09 PM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "files_folder.h"

class FolderDynamic : public FilesFolder {
 public:

  FolderDynamic();
  virtual ~FolderDynamic();

  virtual int GetImage();
  virtual BOOL Edit(DWORD l_dwordValue = 0);

  virtual LPENTRY GetNewCopy();
  virtual LPCWSTR GetAlias();
  LPCWSTR GetConfiguration();
  void SetConfiguration(LPCWSTR lp_strConfig);

  virtual bool Save(picojson::object& entryObject);
  virtual bool Load(picojson::object& entryObject);

 protected:

  virtual CTime CurrentTime() const;

  CString m_csConfiguration;
};

typedef FolderDynamic* LPFOLDERDYNAMIC;
