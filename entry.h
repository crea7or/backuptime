// Document modified at : Thursday, May 13, 2010 9:14:11 PM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "picojson_utils.h"

enum TYPE_ENTRY
{
  TYPE_NULL = 0x00,
  TYPE_EVENT_TIME = 0x01, // each event hold two numbers
  // 0x02
  TYPE_SCHEDULE = 0x03,
  TYPE_MESSAGE = 0x04,
  TYPE_FOLDER = 0x05,
  TYPE_FILTER = 0x06,
  TYPE_FOLDER_DYNAMIC = 0x07,
  TYPE_ACTION_COPY = 0x11,
  TYPE_ACTION_EXECUTE = 0x14,
  TYPE_ACTION_SHOWMESSAGE = 0x1D,
  TYPE_EVENT_DEVICE = 0x1A, // each event hold two numbers
  // 0x1B
  TYPE_ACTION_PLAYSOUND = 0x17,
  TYPE_EVENT_SYSTEM = 0x20, // each event hold two numbers
  // 0x21
  TYPE_ACTION_7ZIP = 0x23,
  TYPE_ACTION_PAUSE = 0x26,
  // 0x29,
  // 0x2A,
  TYPE_ACTION_DELETE = 0x2B,
  TYPE_FOLDER_CUSTOM = 0x2E,
  TYPE_ACTION_POWER = 0x2F, // next 32
  TYPE_ACTION_SYNC = 0x32,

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

class Entry
{
public:
  Entry( TYPE_ENTRY entryType = TYPE_NULL );
  virtual ~Entry();

  // Copy constructor
  Entry& operator=( const Entry& entry );
  Entry( const Entry &entry );

  // Getting display information for CListCtrl
  virtual BOOL GetListDispInfo( LVITEM* listItemPtr ) = 0;
  virtual int GetImage() = 0;

  // Getting new object
  virtual Entry* GetNewCopy() = 0;

  virtual BOOL Edit( DWORD = 0 ) = 0;

  int GetListItem();
  void SetListItem( const int l_intListItem );
  BOOL CompareAlias( LPCWSTR );
  virtual LPCWSTR GetAlias();
  void SetAlias( LPCWSTR );
  LPCWSTR GetDescription();
  void SetDescription( LPCWSTR );
  LPCWSTR GetInfo();
  void SetInfo( LPCWSTR );
  LPCWSTR GetItemName();

  TYPE_ENTRY GetType();

  // Unique for every object in this process and never copied, so a running job can
  // find the original of an action after the user edited or deleted others.
  uint64_t GetRuntimeId() const
  {
    return runtimeId;
  }

  BOOL IsReadOnly();
  void SetReadOnly( const BOOL l_boolReadOnly );

  void SetActive( const BOOL l_boolActive );
  BOOL IsActive();

  static BOOL IsValid( Entry* entryPtr );

  virtual bool Save( picojson::object& entryObject );
  virtual bool Save( picojson::object& entryObject, const ENTRY_FIELDS fileds );
  virtual bool Load( picojson::object& entryObject );

protected:

  TYPE_ENTRY type;
  BOOL readOnly;
  BOOL active;

  CString alias;
  CString info;
  CString itemName;
  CString description;

  int listItemIndex;

private:

  uint64_t runtimeId;
};

typedef Entry* LPENTRY;
