// Document modified at : Sunday, January 24, 2010 4:12:20 AM , by user : Pavel Sokolov , from computer : CREA7OR
// CEFolderCustom.h: interface for the CEFolderCustom class.
#pragma once

#include "CEFolderDynamic.h"

class CEFolderCustom : public CEFolderDynamic
{
public:
  CEFolderCustom();
  virtual ~CEFolderCustom();

  CEFolderCustom& operator=( const CEFolderCustom& l_ceEntry );
  CEFolderCustom( const CEFolderCustom &l_ceEntry );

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


  virtual BOOL Serialize( CArchive* lp_mfcArchive );
  virtual bool Save( picojson::object& entryObject );
  virtual bool Load( picojson::object& entryObject );

protected:

  BOOL m_boolRegMode;
  BYTE m_byteHkey;
};

typedef CEFolderCustom* LPFOLDERCUSTOM;
