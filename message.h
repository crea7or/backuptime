// Document modified at : Thursday, May 13, 2010 9:15:03 PM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "entry.h"

enum TYPE_MESSAGE_ICON
{
  MICON_INFO = 0,
  MICON_QUESTION = 1,
  MICON_WARNING = 2,
  MICON_ERROR = 3,
  MICON_DONE = 4,
  MICON_FAILED = 5,
  MICON_DEVICE = 6,
};

class Message : public Entry
{
public:
  Message( LPCWSTR lp_strMessage = NULL );
  virtual ~Message();

  LPENTRY GetNewCopy();

  BOOL Edit( DWORD );

  virtual BOOL GetListDispInfo( LVITEM* listItemPtr );
  virtual int GetImage();

  void SetIcon( const TYPE_MESSAGE_ICON );
  TYPE_MESSAGE_ICON GetIcon();

  virtual bool Save( picojson::object& entryObject );
  virtual bool Load( picojson::object& entryObject );

protected:

  CTime m_mfcMessageTime;
  TYPE_MESSAGE_ICON m_enIconType;

};


typedef Message* LPMESSAGE;
