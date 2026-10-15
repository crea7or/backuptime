// Document modified at : Thursday, May 13, 2010 9:14:32 PM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"

#include "schedule.h"

#include <utility>
#include <vector>

#include "advanced_filter.h"
#include "schedule_dialog.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

Schedule::Schedule() : Entry(TYPE_SCHEDULE) {
  m_dwordTicks = 0;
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
  Event* matched = nullptr;
  CompactTime previous;
  if (!m_ceEvents.Check(eventData, triggerResult, &matched, &previous)) {
    return FALSE;
  }
  try {
    if (StartActions()) {
      return TRUE;
    }
  } catch (...) {
    matched->SetLastActivationTime(previous);
    triggerResult.Reset();
    throw;
  }
  matched->SetLastActivationTime(previous);
  triggerResult.Reset();
  return FALSE;
}

BOOL Schedule::StartActions() {
  if (!IsActive()) {
    return FALSE;
  }
  SYSTEMTIME st(triggerResult.time.ToSystemTime());
  CString activation_info;
  CEHelper::GetTimeDateFormat(&st, nullptr, nullptr, &activation_info, LOCALE_SSHORTDATE, FALSE);
  if (!SubmitJob()) {
    return FALSE;
  }
  lastActivationTime = triggerResult.time;
  info = activation_info;
  return TRUE;
}

BOOL Schedule::SubmitJob() {
  return Core()->GetJobs()->StartNew(this);
}

EVENT_RESULT Schedule::GetEventResult() const {
  return triggerResult;
}

BOOL Schedule::Edit(DWORD) {
  Schedule working_copy(*this);
  using Binding = AdvancedFilter::ProgressBinding;
  std::vector<std::pair<Binding, Binding>> origins;
  for (int i = 0; i < m_ceActions.GetEntriesCount(); ++i) {
    AdvancedFilter* original = dynamic_cast<AdvancedFilter*>(m_ceActions.GetEntry(i));
    AdvancedFilter* draft = dynamic_cast<AdvancedFilter*>(working_copy.GetActions()->GetEntry(i));
    if (original && draft) {
      origins.emplace_back(draft->CaptureProgress(), original->CaptureProgress());
    }
  }
  if (RunEditor(&working_copy) == IDOK) {
    std::vector<std::pair<int, Binding>> survivors;
    for (int i = 0; i < working_copy.GetActions()->GetEntriesCount(); ++i) {
      AdvancedFilter* draft = dynamic_cast<AdvancedFilter*>(working_copy.GetActions()->GetEntry(i));
      if (draft) {
        for (const auto& origin : origins) {
          if (draft->CaptureProgress() == origin.first) {
            survivors.emplace_back(i, origin.second);
            break;
          }
        }
      }
    }
    *this = working_copy;
    for (const auto& survivor : survivors) {
      dynamic_cast<AdvancedFilter*>(m_ceActions.GetEntry(survivor.first))->RestoreProgress(survivor.second);
    }
    return TRUE;
  }
  return FALSE;
}

INT_PTR Schedule::RunEditor(Schedule* working_copy) {
  ScheduleDialog dialog(working_copy);
  return dialog.DoModal();
}
