// Document modified at : Monday, May 03, 2010 9:23:19 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CE7Zip.h: interface for the CE7Zip class.
#pragma once

#include "Common/MyVector.h"

struct CDirItem;

class CE7Zip
{
public:
  CE7Zip();
  ~CE7Zip();

  BOOL AddFileToArchive( LPCTSTR lp_wstrFileName, LPCTSTR lp_wstrFullPath );
  BOOL CloseArhive( LPCTSTR lp_wstrArchiveName );

  LPCTSTR GetArchiveName()
  {
    return m_csName;
  }
  void	SetArchiveName( LPCTSTR lp_strName )
  {
    m_csName = lp_strName;
  }

private:

  CString m_csName;
  CObjectVector<CDirItem> dirItems;

};

typedef CE7Zip* LP7ZIP;
