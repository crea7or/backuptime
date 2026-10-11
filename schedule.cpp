// Document modified at : Thursday, May 13, 2010 9:14:32 PM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"

#include "schedule.h"

#include "schedule_dialog.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

Schedule::Schedule() : Entry(TYPE_SCHEDULE) {
  SetActive(TRUE);
  SetDeleteAfterEvent(FALSE);
}

Schedule::~Schedule() {
}

LPENTRY Schedule::GetNewCopy() {
  Schedule* entryPtr = new Schedule;
  *entryPtr = *this;
  return entryPtr;
}

bool Schedule::Save(picojson::object& entryObject) {
  if (!Entry::Save(entryObject, (ENTRY_FIELDS)(FIELD_ALIAS | FIELD_ACTIVE | FIELD_INFO))) {
    return false;
  }

  entryObject["last_activation_time"] = picojson::value((int64_t)lastActivationTime.GetInMinutes());
  entryObject["delete_after_event"] = picojson::value(m_boolDeleteAfterEvent ? true : false);

  if (!m_ceActions.Save(entryObject, "actions")) {
    return false;
  }
  if (!m_ceEvents.Save(entryObject, "events")) {
    return false;
  }

  return true;
}

bool Schedule::Load(picojson::object& entryObject) {
  if (!Entry::Load(entryObject)) {
    return false;
  }

  lastActivationTime.SetFromMinutes(picojson::getInt64(entryObject, "last_activation_time", 0));
  m_boolDeleteAfterEvent = (BOOL)picojson::getBool(entryObject, "delete_after_event", false);

  if (!m_ceActions.Load(entryObject, "actions")) {
    return false;
  }
  if (!m_ceEvents.Load(entryObject, "events")) {
    return false;
  }

  return true;
}

LPACTIONSCONTAINER Schedule::GetActions() {
  return &m_ceActions;
}

LPEVENTSCONTAINER Schedule::GetEvents() {
  return &m_ceEvents;
}

int Schedule::GetImage() {
  if (IsActive()) {
    return ICON_SCHEDULE;
  } else {
    return ICON_SCHEDULE_GRAY;
  }
}

BOOL Schedule::GetListDispInfo(LVITEM* listItemPtr) {
  BOOL result = FALSE;
  if (listItemPtr->mask & LVIF_TEXT) {
    switch (listItemPtr->iSubItem) {
      case 0:  // Title
        listItemPtr->pszText = LPWSTR(LPCWSTR(alias));
        break;
      case 1:  // Actions
        listItemPtr->pszText = LPWSTR(m_ceActions.GetEntrysNamesList());
        break;
      case 2:  // Events
        listItemPtr->pszText = LPWSTR(m_ceEvents.GetEntrysNamesList());
        break;
      case 3:
        listItemPtr->pszText = LPWSTR(LPCWSTR(info));
    }
  }
  if (listItemPtr->mask & LVIF_IMAGE) {
    listItemPtr->iImage = GetImage();
  }
  return result;
}

BOOL Schedule::Check(const EVENT_DATA& eventData) {
  triggerResult.Reset();
  BOOL result = m_ceEvents.Check(eventData, triggerResult);
  if (result) {
    // start action if any event match
    StartActions();
  }
  return result;
}

void Schedule::StartActions() {
  if (IsActive()) {
    lastActivationTime = triggerResult.time;
    SYSTEMTIME st(lastActivationTime.ToSystemTime());
    info.Empty();
    CEHelper::GetTimeDateFormat(&st, NULL, NULL, &info, LOCALE_SSHORTDATE, FALSE);
    Core()->GetJobs()->StartNew(this);
  }
}

EVENT_RESULT Schedule::GetEventResult() const {
  return triggerResult;
}

BOOL Schedule::Edit(DWORD) {
  BOOL result = FALSE;
  ScheduleDialog l_mfcDiaog(this);
  if (l_mfcDiaog.DoModal() == IDOK) {
    result = TRUE;
  }
  return result;
}
