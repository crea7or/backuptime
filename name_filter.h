// Document modified at : Thursday, May 13, 2010 9:13:20 PM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

// file name is changed due to conflict with atl files

#include "entry.h"

class Filter : public Entry
{
public:
  Filter();
  virtual ~Filter();

  Filter& operator=( const Filter& l_ceListEntry );
  Filter( const Filter &l_ceListEntry );

  LPENTRY GetNewCopy();
  BOOL Edit( DWORD = 0 );

  virtual BOOL GetListDispInfo( LVITEM* listItemPtr );
  virtual int GetImage();
  BOOL Match( LPCTSTR lp_strFilename );
  BOOL CheckExtension( LPCTSTR lp_strExt );

  virtual BOOL Serialize( CArchive* mfcArchivePtr );
  virtual bool Save( picojson::object& entryObject );

};

typedef Filter* LPFILTER;
