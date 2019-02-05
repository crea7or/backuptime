// Document modified at : Thursday, May 13, 2010 9:18:09 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CEFolderDynamic.h: interface for the CEFolderDynamic class.
#pragma once

#include "CEFolderDynamic.h"

class CEFolderDynamic : public CEFolder
{
public:
  CEFolderDynamic();
  virtual ~CEFolderDynamic();

  CEFolderDynamic& operator=( const CEFolderDynamic& l_ceListEntry );
  CEFolderDynamic( const CEFolderDynamic &l_ceListEntry );

  virtual int GetImage();

  virtual BOOL Edit( DWORD l_dwordValue = 0 );

  virtual LPENTRY GetNewCopy();
  virtual LPCTSTR GetAlias();
  LPCTSTR GetConfiguration();
  void SetConfiguration( LPCTSTR lp_strConfig );

  virtual BOOL Serialize( CArchive* mfcArchivePtr );
  virtual bool Save( picojson::object& entryObject );
  virtual bool Load( picojson::object& entryObject );

protected:

  CString m_csConfiguration;

};


typedef CEFolderDynamic* LPFOLDERDYNAMIC;
