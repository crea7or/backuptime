// Document modified at : Sunday, January 24, 2010 4:12:20 AM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "folder_dynamic.h"

enum class CUSTOM_FOLDER_TYPE : uint8_t
{
  ENVIRONMENT = 0,
  REGISTRY = 1,
  EVENT_RESULT = 2,
};

class FolderCustom : public FolderDynamic
{
public:
  FolderCustom();
  virtual ~FolderCustom();

  virtual LPENTRY GetNewCopy();
  virtual LPCTSTR GetAlias();

  CString MakePreview( CUSTOM_FOLDER_TYPE customType, LPCWSTR descriptionPtr, LPCWSTR configurationPtr, BYTE hkeyValue, EVENT_RESULT* eventResultPtr = NULL );
  virtual BOOL Edit( DWORD l_dwordValue = 0 );
  virtual int GetImage();
  CUSTOM_FOLDER_TYPE GetCustomType() const;
  void SetCustomType( const CUSTOM_FOLDER_TYPE type );
  BYTE GetHkey() const;
  void SetHkey( BYTE l_byteHkey );

  void SetEventData( const EVENT_RESULT& value );

  virtual bool Save( picojson::object& entryObject );
  virtual bool Load( picojson::object& entryObject );

protected:

  EVENT_RESULT eventResult;
  CUSTOM_FOLDER_TYPE customType;
  BYTE m_byteHkey;

};

typedef FolderCustom* LPFOLDERCUSTOM;
