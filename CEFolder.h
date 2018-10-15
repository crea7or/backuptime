// Document modified at : Thursday, May 13, 2010 9:13:01 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CEFolder.h: interface for the CEFolder class.
#pragma once

#include "CEEntry.h"
#include "CEFiltersContainer.h"

class CEFolder : public CEEntry
{
public:
  CEFolder( LPCTSTR lp_strName = NULL );
  virtual ~CEFolder();

  CEFolder& operator=( const CEFolder& l_ceListEntry );
  CEFolder( const CEFolder &l_ceListEntry );

  virtual BOOL Edit( DWORD l_dwordValue = 0 );

  LPENTRY GetNewCopy();

  virtual BOOL GetListDispInfo( LVITEM* lp_mfcListItem );
  virtual int GetImage();

  LPFILTERSCONTAINER GetFilters();

  void Calculate();

  void SetContent( const BOOL l_boolContent );
  BOOL GetContent();
  void SetSubFolders( const BOOL l_boolSubFolders );
  BOOL GetSubFolders();

  virtual BOOL Serialize( CArchive* lp_mfcArchive );
  virtual bool Save( picojson::object& entryObject );
  virtual bool Load( picojson::object& entryObject );

protected:

  CEFiltersContainer m_ceFilters;
  DWORD64 m_dword64Size;
  DWORD64 m_dword64Folders;
  DWORD64 m_dword64Files;
  BOOL m_boolContentOnly;
  BOOL m_boolSubFolders;

};

typedef CEFolder* LPFOLDER;