// Document modified at : Thursday, May 13, 2010 9:15:03 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CEMessage.h: interface for the CEMessage class.
#pragma once

#include "CEEntry.h"

enum TYPE_MESSAGE_ICON
{
  MICON_INFO = 0,
  MICON_QUESTION = 1,
  MICON_WARNING = 2,
  MICON_ERROR = 3
};

class CEMessage : public CEEntry
{
public:
  CEMessage( LPCTSTR lp_strMessage = NULL );
  virtual ~CEMessage();

  CEMessage& operator=( const CEMessage& l_ceMessage );
  CEMessage( const CEMessage &l_ceMessage );

  LPENTRY GetNewCopy();

  BOOL Edit( DWORD );

  virtual BOOL GetListDispInfo( LVITEM* lp_mfcListItem );
  virtual int GetImage();

  void SetIcon( const TYPE_MESSAGE_ICON );
  TYPE_MESSAGE_ICON GetIcon();

  virtual BOOL Serialize( CArchive* lp_mfcArchive );
  virtual bool Save( picojson::object& entryObject );
  virtual bool Load( picojson::object& entryObject );

protected:

  CTime m_mfcMessageTime;
  TYPE_MESSAGE_ICON m_enIconType;

};


typedef CEMessage* LPMESSAGE;