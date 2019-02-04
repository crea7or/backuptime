#pragma once

#include "event.h"

class EventDevice : public Event
{
public:
  EventDevice();
  virtual ~EventDevice();

  LPENTRY GetNewCopy();

  virtual BOOL Edit( DWORD = 0 )
  {
    return FALSE;
  };

  virtual BOOL Check( const WPARAM wParam, const LPARAM lParam );

  //virtual BOOL GetListDispInfo( LVITEM* lp_mfcListItem );
  virtual int GetImage();

  virtual BOOL Serialize( CArchive* lp_mfcArchive );
  virtual bool Save( picojson::object& entryObject );
  virtual bool Load( picojson::object& entryObject );

protected:

  CString deviceNameMask;
  bool deviceEventLoad;

};

typedef EventDevice* LPEVENTDEVICE;
