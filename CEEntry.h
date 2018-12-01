// Document modified at : Thursday, May 13, 2010 9:14:11 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CEEntry.h: interface for the CEEntry class.
#pragma once

#include "picojson_utils.h"

enum TYPE_ENTRY
{
  TYPE_NULL = 0,
  TYPE_EVENT_TIME = 1,
  TYPE_EVENT_SYSTEM = 2,
  TYPE_SCHEDULE = 3,
  TYPE_MESSAGE = 4,
  TYPE_FOLDER = 5,
  TYPE_FILTER = 6,
  TYPE_FOLDER_DYNAMIC = 7,
  TYPE_ACTION_COPY = 0x11,
  TYPE_ACTION_EXECUTE = 0x14,
  TYPE_ACTION_SHOWMESSAGE = 0x1D,
  TYPE_ACTION_SENDMESSAGE = 0x1A,
  TYPE_ACTION_PLAYSOUND = 0x17,
  TYPE_ACTION_FTP_UPLOAD = 0x20,
  TYPE_ACTION_7ZIP = 0x23,
  TYPE_ACTION_PAUSE = 0x26,
  TYPE_FTP_FOLDER = 0x29,
  TYPE_FTP_FOLDER_DYNAMIC = 0x2A,
  TYPE_ACTION_DELETE = 0x2B,
  TYPE_FOLDER_CUSTOM = 0x2E,
  TYPE_ACTION_POWER = 0x2F // next 32
};

enum ENTRY_FIELDS : DWORD
{
  FIELD_NONE = 0,
  FIELD_ALIAS = 1 << 0,
  FIELD_INFO = 1 << 1,
  FIELD_DESCRIPTION = 1 << 2,
  FIELD_READONLY = 1 << 3,
  FIELD_ACTIVE = 1 << 4,
  FIELD_ALL = 0xFFFFFFFF,
};

class CEEntry
{
public:
  CEEntry( TYPE_ENTRY l_enType = TYPE_NULL );
  virtual ~CEEntry();

  // Copy constructor
  CEEntry& operator=( const CEEntry& l_ceListEntry );
  CEEntry( const CEEntry &l_ceListEntry );

  // Getting display information for CListCtrl
  virtual BOOL GetListDispInfo( LVITEM* lp_mfcListItem ) = 0;
  virtual int GetImage() = 0;

  // Getting new object
  virtual CEEntry* GetNewCopy() = 0;

  virtual BOOL Edit( DWORD = 0 ) = 0;

  int GetListItem();
  void SetListItem( const int l_intListItem );
  BOOL CompareAlias( LPCTSTR );
  virtual LPCTSTR GetAlias();
  void SetAlias( LPCTSTR );
  LPCTSTR GetDescription();
  void SetDescription( LPCTSTR );
  LPCTSTR GetInfo();
  void SetInfo( LPCTSTR );
  LPCTSTR GetItemName();

  TYPE_ENTRY GetType();

  BOOL IsReadOnly();
  void SetReadOnly( const BOOL l_boolReadOnly );

  void SetActive( const BOOL l_boolActive );
  BOOL IsActive();

  static BOOL IsValid( CEEntry* lp_ceEntry );

  virtual BOOL Serialize( CArchive* lp_mfcArchive );
  virtual bool Save( picojson::object& entryObject );
  virtual bool Save( picojson::object& entryObject, const ENTRY_FIELDS fileds );
  virtual bool Load( picojson::object& entryObject );

  BYTE GetVersion()
  {
    return m_byteVersion;
  };

  void SetVersion( BYTE l_byteVersion )
  {
    m_byteVersion = l_byteVersion;
  };

  BOOL IsInEdit()
  {
    return m_boolInEdit;
  };

  void SetInEdit( BOOL l_boolInEdit )
  {
    m_boolInEdit = l_boolInEdit;
  };



protected:

  BYTE m_byteVersion;

  TYPE_ENTRY m_enType;
  BOOL m_boolReadOnly;
  BOOL m_boolActive;
  BOOL m_boolInEdit;

  CString m_csAlias;
  CString m_csInfo;
  CString m_csItemName;
  CString m_csDescription;

  int m_intListItem;

};

typedef CEEntry* LPENTRY;