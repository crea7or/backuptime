// Document modified at : Thursday, May 13, 2010 9:18:55 PM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"

#include "action_pause.h"

#include "action_pause_dialog.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

ActionPause::ActionPause() : Action(TYPE_ACTION_PAUSE) {
  m_dwordMilliseconds = 1;
}

ActionPause::~ActionPause() {
}

DWORD ActionPause::GetPause() {
  return m_dwordMilliseconds;
}

void ActionPause::SetPause(DWORD l_dwordMilliseconds) {
  m_dwordMilliseconds = l_dwordMilliseconds;
}

bool ActionPause::Save(picojson::object& entryObject) {
  if (!Action::Save(entryObject)) {
    return false;
  }

  entryObject["milliseconds"] = picojson::value((int64_t)m_dwordMilliseconds);

  return true;
}

bool ActionPause::Load(picojson::object& entryObject) {
  if (!Action::Load(entryObject)) {
    return false;
  }

  m_dwordMilliseconds = (UINT)picojson::getInt64(entryObject, "milliseconds", 0);

  return true;
}

LPENTRY ActionPause::GetNewCopy() {
  LPACTIONPAUSE entryPtr = new ActionPause;
  *entryPtr = *this;
  return entryPtr;
}

BOOL ActionPause::StartAction(const Job* job) {
  DWORD remaining = m_dwordMilliseconds;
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

BOOL ActionPause::Edit(DWORD) {
  BOOL result = FALSE;
  ActionPauseDialog l_mfcDialog(this);
  if (l_mfcDialog.DoModal() == IDOK) {
    result = TRUE;
  }
  return result;
}
