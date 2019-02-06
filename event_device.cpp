#include "stdafx.h"
#include "event_device.h"
#include <dbt.h>

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

EventDevice::EventDevice() : Event( TYPE_EVENT_DEVICE )
{}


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

BOOL EventDevice::Serialize( CArchive* mfcArchivePtr )
{
  BOOL result = TRUE;
  Entry::Serialize( mfcArchivePtr );
  if ( mfcArchivePtr->IsStoring() )
  {
  }
  else
  {
  }
  return result;
}

BOOL EventDevice::Check( const WPARAM wParam, const LPARAM lParam )
{
  // valid only for these events
  DEV_BROADCAST_HDR* deviceHdrPtr = ( DEV_BROADCAST_HDR* )lParam;
  if ( wParam == DBT_DEVICEARRIVAL || wParam == DBT_DEVICEREMOVECOMPLETE )
  {
    // exact device detection
    if ( deviceHdrPtr->dbch_devicetype == DBT_DEVTYP_VOLUME )
    {
      DEV_BROADCAST_VOLUME* volumePtr = ( DEV_BROADCAST_VOLUME* )lParam;
      //volumePtr->dbcv_unitmask
    }
  }
  return FALSE;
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
