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

EntryPointer EventsContainer::GetNew(const EntryType entry_type) {
  EntryPointer entry = NULL;
  switch (entry_type) {
    case TYPE_EVENT_SYSTEM:
      entry = new EventSystem;
      break;
    case TYPE_EVENT_TIME:
      entry = new EventTime;
      break;
    case TYPE_EVENT_DEVICE:
      entry = new EventDevice;
      break;
  }
  return entry;
}

BOOL EventsContainer::Check(const EventData& event_data, EventResult& trigger_result, Event** matched, CompactTime* previous) {
  if (matched) {
    *matched = nullptr;
  }
  BOOL result = FALSE;
  EventPointer event = dynamic_cast<EventPointer>(GetFirstEntry());
  while (event != NULL) {
    if (event->GetType() == event_data.type) {
      trigger_result.Reset();
      const CompactTime old_activation = event->GetLastActivationTime();
      result = event->Check(event_data, trigger_result);
      if (result) {
        if (matched) {
          *matched = event;
        }
        if (previous) {
          *previous = old_activation;
        }
        // event triggered
        break;
      }
    }
    event = dynamic_cast<EventPointer>(GetNextEntry());
  }
  return result;
}
