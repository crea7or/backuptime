// Document modified at : Thursday, May 13, 2010 9:18:41 PM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"

#include "event_system.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

EventSystem::EventSystem() : Event(TYPE_EVENT_SYSTEM) {
  event_ = 0;
  info_ = item_name_;
  read_only_ = TRUE;
}

EventSystem::~EventSystem() {
}

EntryPointer EventSystem::GetNewCopy() {
  EventSystemPointer entry = new EventSystem;
  *entry = *this;
  return entry;
}

BOOL EventSystem::Check(const EventData&, EventResult& trigger_result) {
  BOOL result = FALSE;
  if (result) {
    FillResult(trigger_result);
  }
  return result;
}

void EventSystem::SetEvent(const UINT event) {
  event_ = event;
}

UINT EventSystem::GetEvent() {
  return event_;
}
