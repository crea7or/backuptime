// Document modified at : Thursday, May 13, 2010 9:13:20 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CEFilter.h: interface for the CEFilter class.
#pragma once

#include "CEEntry.h"

class CEFilter : public CEEntry
{
public:
  CEFilter();
  virtual ~CEFilter();

  CEFilter& operator=( const CEFilter& l_ceListEntry );
  CEFilter( const CEFilter &l_ceListEntry );

  LPENTRY GetNewCopy();
  BOOL Edit( DWORD = 0 );

  virtual BOOL GetListDispInfo( LVITEM* lp_mfcListItem );
  virtual int GetImage();
  BOOL Match( LPCTSTR lp_strFilename );
  BOOL CheckExtension( LPCTSTR lp_strExt );

  virtual BOOL Serialize( CArchive* lp_mfcArchive );
  virtual bool Save( picojson::object& entryObject );

};

typedef CEFilter* LPFILTER;