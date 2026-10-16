// Document modified at : Thursday, May 13, 2010 9:18:55 PM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"

#include "action_pause.h"


#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

ActionPause::ActionPause() : Action(TYPE_ACTION_PAUSE) {
  milliseconds_ = 1;
}

ActionPause::~ActionPause() {
}

DWORD ActionPause::GetPause() {
  return milliseconds_;
}

void ActionPause::SetPause(DWORD milliseconds) {
  milliseconds_ = milliseconds;
}

bool ActionPause::Save(picojson::object& entry_object) {
  if (!Action::Save(entry_object)) {
    return false;
  }

  entry_object["milliseconds"] = picojson::value((int64_t)milliseconds_);

  return true;
}

bool ActionPause::Load(picojson::object& entry_object) {
  if (!Action::Load(entry_object)) {
    return false;
  }

  milliseconds_ = (UINT)picojson::getInt64(entry_object, "milliseconds", 0);

  return true;
}

EntryPointer ActionPause::GetNewCopy() {
  ActionPausePointer entry = new ActionPause;
  *entry = *this;
  return entry;
}

BOOL ActionPause::StartAction(const Job* job) {
  DWORD remaining = milliseconds_;
  while (remaining) {
    if (job && job->IsCancelled())
      return FALSE;
    const DWORD interval = std::min<DWORD>(remaining, 50);
    WaitInterval(interval);
    remaining -= interval;
  }
  return !job || !job->IsCancelled();
}

void ActionPause::WaitInterval(DWORD milliseconds) {
  Sleep(milliseconds);
}
