#pragma once

#include "event.h"

enum class DEVICE_STATE : uint8_t
{
  NO_STATE = 0,
  CONNECTED = 1 << 0,
  DISCONNECTED = 1 << 1,
};

// handle WM_DEVICECHANGE message
class EventDevice : public Event
{
public:
  EventDevice();
  virtual ~EventDevice();

  LPENTRY GetNewCopy();

  virtual BOOL GetListDispInfo( LVITEM* listItemPtr );
  virtual int GetImage();

  virtual BOOL Check( const EVENT_DATA& eventData, EVENT_RESULT& triggerResult );
  virtual BOOL Edit( DWORD = 0 );

  DEVICE_STATE GetStates() const;
  void SetStates( const DEVICE_STATE stat );
  BOOL GetStateFilter( const DEVICE_STATE stat ) const;
  void SetStateFilter( const DEVICE_STATE stat, BOOL value );

  virtual bool Save( picojson::object& entryObject );
  virtual bool Load( picojson::object& entryObject );

  CString GetDeviceName() const;
  void SetDeviceName( const CString& name );

protected:

  std::wstring deviceNameMask;
  DEVICE_STATE deviceState;

};

typedef EventDevice* LPEVENTDEVICE;

