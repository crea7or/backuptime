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

EntryPointer SchedulesContainer::GetNew(const EntryType entry_type) {
  EntryPointer entry = NULL;
  switch (entry_type) {
    case TYPE_SCHEDULE:
      entry = new Schedule;
      break;
  }
  return entry;
}

BOOL SchedulesContainer::Check(const EventData& event_data, const std::function<void(Schedule*)>& before_delete) {
  BOOL changed = FALSE;
  for (int index = 0; index < GetEntriesCount();) {
    Schedule* schedule = static_cast<Schedule*>(GetEntry(index));
    if (schedule->IsActive() && schedule->Check(event_data) && schedule->IsDeleteAfterEvent()) {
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

BOOL SchedulesContainer::IsActive(const CEListCtrlPointer list_ctrl) {
  BOOL result = FALSE;
  SchedulePointer entry = dynamic_cast<SchedulePointer>(GetEntryFromList(list_ctrl));
  if (entry != NULL) {
    result = entry->IsActive();
  }
  return result;
}
