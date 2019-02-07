#include "stdafx.h"
#include "event_device.h"
#include "event_device_dialog.h"
#include <dbt.h>

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

inline DEVICE_STATE operator |( DEVICE_STATE a, DEVICE_STATE b )
{
  return static_cast< DEVICE_STATE >( static_cast< uint8_t >( a ) | static_cast< uint8_t >( b ) );
}

inline DEVICE_STATE operator &( DEVICE_STATE a, DEVICE_STATE b )
{
  return static_cast< DEVICE_STATE >( static_cast< uint8_t >( a ) & static_cast< uint8_t >( b ) );
}

inline DEVICE_STATE operator ~( DEVICE_STATE a )
{
  return static_cast< DEVICE_STATE >( ~static_cast< uint8_t >( a ) );
}

EventDevice::EventDevice() : Event( TYPE_EVENT_DEVICE )
{
  deviceState = DEVICE_STATE::NO_STATE;
}

EventDevice::~EventDevice()
{}

LPENTRY EventDevice::GetNewCopy()
{
  LPEVENTDEVICE entryPtr = new EventDevice;
  *entryPtr = *this;
  return entryPtr;
}

int EventDevice::GetImage()
{
  return ICON_EVENT_DEVICE;
}

DEVICE_STATE EventDevice::GetStates() const
{
  return deviceState;
}

void EventDevice::SetStates( const DEVICE_STATE stat )
{
  deviceState = stat;
}

BOOL EventDevice::GetStateFilter( const DEVICE_STATE stat ) const
{
  return ( deviceState & stat ) != DEVICE_STATE::NO_STATE;
}

void EventDevice::SetStateFilter( const DEVICE_STATE stat, BOOL value )
{
  if ( value )
  {
    deviceState = deviceState | stat;
  }
  else
  {
    deviceState = deviceState & ( ~stat );
  }
}

CString EventDevice::GetDeviceName() const
{
  return deviceNameMask;
}

void EventDevice::SetDeviceName( const CString& name )
{
  deviceNameMask = name;
}

BOOL EventDevice::Check( const EVENT_DATA* dataPtr )
{
  BOOL result = FALSE;

  // valid only for these events
  DEV_BROADCAST_HDR* deviceHdrPtr = ( DEV_BROADCAST_HDR* )dataPtr->DATA.MSG.lParam;
  if ( dataPtr->DATA.MSG.wParam == DBT_DEVICEARRIVAL || dataPtr->DATA.MSG.wParam == DBT_DEVICEREMOVECOMPLETE )
  {
    // exact device detection
    if ( deviceHdrPtr->dbch_devicetype == DBT_DEVTYP_VOLUME )
    {
      DEV_BROADCAST_VOLUME* volumePtr = ( DEV_BROADCAST_VOLUME* )dataPtr->DATA.MSG.lParam;
      //volumePtr->dbcv_unitmask
    }
  }

  return result;
}

BOOL EventDevice::GetListDispInfo( LVITEM* lp_mfcListItem )
{
  BOOL result = FALSE;
  result = Event::GetListDispInfo( lp_mfcListItem );
  if ( lp_mfcListItem->mask & LVIF_IMAGE )
  {
    lp_mfcListItem->iImage = GetImage();
  }
  return result;
}

BOOL EventDevice::Edit( DWORD )
{
  BOOL result = FALSE;
  EventDeviceDialog l_mfcDiaog( this );
  if ( l_mfcDiaog.DoModal() == IDOK )
  {
    result = TRUE;
  }
  return result;
}

bool EventDevice::Save( picojson::object& entryObject )
{
  Event::Save( entryObject );

  return true;
}

bool EventDevice::Load( picojson::object& entryObject )
{
  Event::Load( entryObject );

  return true;
}
