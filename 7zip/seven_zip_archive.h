// Document modified at : Monday, May 03, 2010 9:23:19 PM , by user : Pavel Sokolov , from computer : CREA7OR
// seven_zip_archive.h: interface for the CE7Zip class.
#pragma once

#include <string>
#include <vector>

#include "sdk/CPP/Common/MyTypes.h"

struct CDirItem
{
  UInt64 Size;
  FILETIME CTime;
  FILETIME ATime;
  FILETIME MTime;
  std::wstring Name;
  std::wstring FullPath;
  UInt32 Attrib;

  bool isDir() const
  {
    return ( Attrib & FILE_ATTRIBUTE_DIRECTORY ) != 0;
  }
};

class CE7Zip
{
public:
  CE7Zip();
  ~CE7Zip();

  BOOL AddFileToArchive( LPCWSTR lp_wstrFileName, LPCWSTR lp_wstrFullPath );
  BOOL CloseArhive( LPCWSTR lp_wstrArchiveName );

  LPCWSTR GetArchiveName()
  {
    return m_csName;
  }
  void	SetArchiveName( LPCWSTR lp_strName )
  {
    m_csName = lp_strName;
  }

private:

  CString m_csName;
  std::vector<CDirItem> dirItems;

};

typedef CE7Zip* LP7ZIP;
