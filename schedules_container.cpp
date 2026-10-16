// Document modified at : Thursday, May 29, 2003 05:02:41 PM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"

#include "schedules_container.h"


#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

SchedulesContainer::SchedulesContainer() {
}

SchedulesContainer::~SchedulesContainer() {
}

LPENTRY SchedulesContainer::GetNew(const TYPE_ENTRY entryType) {
  LPENTRY entryPtr = NULL;
  switch (entryType) {
    case TYPE_SCHEDULE:
      entryPtr = new Schedule;
      break;
  }
  return entryPtr;
}

BOOL SchedulesContainer::Check(const EVENT_DATA& eventData, const std::function<void(Schedule*)>& before_delete) {
  BOOL changed = FALSE;
  for (int index = 0; index < GetEntriesCount();) {
    Schedule* schedule = static_cast<Schedule*>(GetEntry(index));
    if (schedule->IsActive() && schedule->Check(eventData) && schedule->IsDeleteAfterEvent()) {
      // Jobs own their action/event snapshots. Remove UI observers while the
      // schedule is still alive, then release its container ownership.
      if (before_delete) {
        before_delete(schedule);
      }
      DeleteEntry(schedule);
      changed = TRUE;
    } else {
      ++index;
    }
  }
  return changed;
}

BOOL SchedulesContainer::IsActive(const LPELISTCTRL listCtrlPtr) {
  BOOL result = FALSE;
  LPSCHEDULE entryPtr = dynamic_cast<LPSCHEDULE>(GetEntryFromList(listCtrlPtr));
  if (entryPtr != NULL) {
    result = entryPtr->IsActive();
  }
  return result;
}
