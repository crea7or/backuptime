#include "stdafx.h"
#include "event_device.h"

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

BOOL EventDevice::Serialize( CArchive* lp_mfcArchive )
{
  BOOL l_boolResult = TRUE;
  Entry::Serialize( lp_mfcArchive );
  if ( lp_mfcArchive->IsStoring() )
  {
  }
  else
  {
  }
  return l_boolResult;
}

BOOL EventDevice::Check( const WPARAM wParam, const LPARAM lParam )
{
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
