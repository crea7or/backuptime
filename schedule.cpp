// Document modified at : Thursday, May 13, 2010 9:14:32 PM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"

#include "schedule.h"

#include <utility>
#include <vector>

#include "advanced_filter.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

Schedule::Schedule() : Entry(TYPE_SCHEDULE) {
  ticks_ = 0;
  SetActive(TRUE);
  SetDeleteAfterEvent(FALSE);
}

Schedule::~Schedule() {
}

EntryPointer Schedule::GetNewCopy() {
  Schedule* entry = new Schedule;
  *entry = *this;
  return entry;
}

bool Schedule::Save(picojson::object& entry_object) {
  if (!Entry::Save(entry_object, (EntryFields)(FIELD_ALIAS | FIELD_ACTIVE | FIELD_INFO))) {
    return false;
  }

  entry_object["last_activation_time"] = picojson::value((int64_t)last_activation_time_.GetInMinutes());
  entry_object["delete_after_event"] = picojson::value(delete_after_event_ ? true : false);

  if (!actions_.Save(entry_object, "actions")) {
    return false;
  }
  if (!events_.Save(entry_object, "events")) {
    return false;
  }

  return true;
}

bool Schedule::Load(picojson::object& entry_object) {
  if (!Entry::Load(entry_object)) {
    return false;
  }

  last_activation_time_.SetFromMinutes(picojson::getInt64(entry_object, "last_activation_time", 0));
  delete_after_event_ = (BOOL)picojson::getBool(entry_object, "delete_after_event", false);

  if (!actions_.Load(entry_object, "actions")) {
    return false;
  }
  if (!events_.Load(entry_object, "events")) {
    return false;
  }

  return true;
}

ActionsContainerPointer Schedule::GetActions() {
  return &actions_;
}

EventsContainerPointer Schedule::GetEvents() {
  return &events_;
}

BOOL Schedule::Check(const EventData& event_data) {
  trigger_result_.Reset();
  Event* matched = nullptr;
  CompactTime previous;
  if (!events_.Check(event_data, trigger_result_, &matched, &previous)) {
    return FALSE;
  }
  try {
    if (StartActions()) {
      return TRUE;
    }
  } catch (...) {
    matched->SetLastActivationTime(previous);
    trigger_result_.Reset();
    throw;
  }
  matched->SetLastActivationTime(previous);
  trigger_result_.Reset();
  return FALSE;
}

BOOL Schedule::StartActions() {
  if (!IsActive()) {
    return FALSE;
  }
  SYSTEMTIME st(trigger_result_.time.ToSystemTime());
  CString activation_info;
  CEHelper::GetTimeDateFormat(&st, nullptr, nullptr, &activation_info, LOCALE_SSHORTDATE, FALSE);
  if (!SubmitJob()) {
    return FALSE;
  }
  last_activation_time_ = trigger_result_.time;
  info_ = activation_info;
  return TRUE;
}

BOOL Schedule::SubmitJob() {
  return Core()->GetJobs()->StartNew(this);
}

EventResult Schedule::GetEventResult() const {
  return trigger_result_;
}
