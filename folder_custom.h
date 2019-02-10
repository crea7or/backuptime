// Document modified at : Sunday, January 24, 2010 4:12:20 AM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "folder_dynamic.h"

class FolderCustom : public FolderDynamic
{
public:
  FolderCustom();
  virtual ~FolderCustom();

  virtual LPENTRY GetNewCopy();
  virtual LPCTSTR GetAlias();

  void MakePreview( LPSTRING lp_csString, BOOL l_boolRegMode, LPCTSTR lp_strDescription, LPCTSTR lp_strInfo, BYTE l_byteHkey );

  virtual BOOL Edit( DWORD l_dwordValue = 0 );

  virtual int GetImage()
  {
    return ICON_FOLDER_CUSTOM;
  };

  BOOL GetRegMode()
  {
    return m_boolRegMode;
  };

  void SetRegMode( BOOL l_boolRegMode )
  {
    m_boolRegMode = l_boolRegMode;
  };

  BYTE GetHkey()
  {
    return m_byteHkey;
  };

  void SetHkey( BYTE l_byteHkey )
  {
    m_byteHkey = l_byteHkey;
  };

  virtual bool Save( picojson::object& entryObject );
  virtual bool Load( picojson::object& entryObject );

protected:

  BOOL m_boolRegMode;
  BYTE m_byteHkey;

};

typedef FolderCustom* LPFOLDERCUSTOM;
