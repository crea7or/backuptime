// Document modified at : Thursday, May 13, 2010 9:18:29 PM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"

#include "event.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

Event::Event(EntryType entry_type) : Entry(entry_type) {
  Core()->GetLanguage()->GetString(LNG_GROUP_ENTRY_NAMES, BYTE(entry_type + 0), &alias_);
  Core()->GetLanguage()->GetString(LNG_GROUP_ENTRY_NAMES, BYTE(entry_type + 1), &description_);
}

Event::~Event() {
}

void Event::SetLastActivationTime(const CompactTime& time) {
  last_activation_time_ = time;
}

CompactTime Event::GetLastActivationTime() const {
  return last_activation_time_;
}

bool Event::Save(picojson::object& entry_object) {
  if (!Entry::Save(entry_object)) {
    return false;
  }

  entry_object["last_activation_time"] = picojson::value((int64_t)last_activation_time_.GetInMinutes());

  return true;
}

bool Event::Load(picojson::object& entry_object) {
  if (!Entry::Load(entry_object)) {
    return false;
  }

  last_activation_time_.SetFromMinutes((uint64_t)picojson::getInt64(entry_object, "last_activation_time", 0));

  return true;
}

void Event::FillResult(EventResult& trigger_result) {
  trigger_result.type = type_;
  trigger_result.time = last_activation_time_;
  trigger_result.event_name = GetAlias();
}
