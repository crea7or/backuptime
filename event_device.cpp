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
  return CString( deviceNameMask.c_str());
}

void EventDevice::SetDeviceName( const CString& name )
{
  deviceNameMask = name.GetString();
}

BOOL EventDevice::Check( const EVENT_DATA* dataPtr, EVENT_RESULT& triggerResult )
{
  BOOL result = FALSE;

  // valid only for these events
  DEV_BROADCAST_HDR* deviceHdrPtr = ( DEV_BROADCAST_HDR* )dataPtr->lParam;
  if (( dataPtr->wParam == DBT_DEVICEARRIVAL && GetStateFilter( DEVICE_STATE::CONNECTED )) ||
       ( dataPtr->wParam == DBT_DEVICEREMOVECOMPLETE && GetStateFilter( DEVICE_STATE::DISCONNECTED )))
  {
    // exact device detection
    if ( deviceHdrPtr->dbch_devicetype == DBT_DEVTYP_VOLUME )
    {
      DEV_BROADCAST_VOLUME* volumePtr = ( DEV_BROADCAST_VOLUME* )dataPtr->lParam;
      if ( volumePtr->dbcv_unitmask != 0 )
      {
        wchar_t volumeNameBuffer[_MAX_PATH];
        DWORD volumeSerialNumber;
        DWORD maximumComponentLength;
        DWORD fileSystemFlags;
        std::wstring driveRoot;

        DWORD drives = volumePtr->dbcv_unitmask;
        char driveLetter = 'A';
        while ( drives > 0 )
        {
          if ( drives & 0x01 )
          {
            driveRoot = driveLetter;
            driveRoot += L":\\";
            if ( deviceNameMask.length() > 0 )
            {
              // check drive in driveLetter
              // get volume name because we should match the mask
              if ( GetVolumeInformation( driveRoot.c_str(), volumeNameBuffer, _MAX_PATH, &volumeSerialNumber, &maximumComponentLength, &fileSystemFlags, NULL, 0 ) )
              {
                // check the matching
                if ( PathMatchSpec( volumeNameBuffer, deviceNameMask.c_str()))
                {
                  triggerResult.arrayOfStrings.push_back( driveRoot );
                }
              }
            }
            else
            {
              triggerResult.arrayOfStrings.push_back( driveRoot );
            }
          }
          ++driveLetter;
          drives >>= 1;
        }
      }
    }
  }

  if ( triggerResult.arrayOfStrings.size() > 0 )
  {
    triggerResult.time = CompactTime();
    triggerResult.type = TYPE_EVENT_DEVICE;
    result = TRUE;
  }

  return result;
}

BOOL EventDevice::GetListDispInfo( LVITEM* listItemPtr )
{
  BOOL result = FALSE;
  result = Event::GetListDispInfo( listItemPtr );
  if ( listItemPtr->mask & LVIF_IMAGE )
  {
    listItemPtr->iImage = GetImage();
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

  entryObject[ "device_name_mask" ] = picojson::value( StringUtils::ToUtf8( deviceNameMask ));
  entryObject[ "device_state" ] = picojson::value( ( int64_t )deviceState );

  return true;
}

bool EventDevice::Load( picojson::object& entryObject )
{
  Event::Load( entryObject );

  deviceNameMask = picojson::getWstring( entryObject, "device_name_mask", L"" ).c_str();
  deviceState = ( DEVICE_STATE )picojson::getInt64( entryObject, "device_state", 0 );

  return true;
}

