// Document modified at : Sunday, January 12, 2003 01:55:23 AM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"

#include "events_container.h"


#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

EventsContainer::EventsContainer() {
}

EventsContainer::~EventsContainer() {
}

LPENTRY EventsContainer::GetNew(const TYPE_ENTRY entryType) {
  LPENTRY entryPtr = NULL;
  switch (entryType) {
    case TYPE_EVENT_SYSTEM:
      entryPtr = new EventSystem;
      break;
    case TYPE_EVENT_TIME:
      entryPtr = new EventTime;
      break;
    case TYPE_EVENT_DEVICE:
      entryPtr = new EventDevice;
      break;
  }
  return entryPtr;
}

BOOL EventsContainer::Check(const EVENT_DATA& eventData, EVENT_RESULT& triggerResult, Event** matched, CompactTime* previous) {
  if (matched) {
    *matched = nullptr;
  }
  BOOL result = FALSE;
  LPEVENT eventPtr = dynamic_cast<LPEVENT>(GetFirstEntry());
  while (eventPtr != NULL) {
    if (eventPtr->GetType() == eventData.type) {
      triggerResult.Reset();
      const CompactTime old_activation = eventPtr->GetLastActivationTime();
      result = eventPtr->Check(eventData, triggerResult);
      if (result) {
        if (matched) {
          *matched = eventPtr;
        }
        if (previous) {
          *previous = old_activation;
        }
        // event triggered
        break;
      }
    }
    eventPtr = dynamic_cast<LPEVENT>(GetNextEntry());
  }
  return result;
}
