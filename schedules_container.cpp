// Document modified at : Thursday, May 29, 2003 05:02:41 PM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"

#include "schedules_container.h"

#include "schedule_dialog.h"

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

void SchedulesContainer::AddListCtrlColumns(LPELISTCTRL listCtrlPtr, const BOOL /*twoColumns*/) {
  AbstractContainer::AddListCtrlColumns(listCtrlPtr);

  int l_intListCtrlSize;
  CRect l_mfcRect;
  listCtrlPtr->GetClientRect(l_mfcRect);
  l_intListCtrlSize = l_mfcRect.Width() / 4;
  CString l_csString;

  LVCOLUMN l_stColumn;
  l_stColumn.mask = LVCF_TEXT | LVCF_WIDTH;
  l_stColumn.cx = l_intListCtrlSize;
  Core()->GetLanguage()->GetString(0x81, 0x00, &l_csString);
  l_stColumn.pszText = LPWSTR(LPCWSTR(l_csString));
  listCtrlPtr->InsertColumn(0, &l_stColumn);
  l_stColumn.cx = l_intListCtrlSize;
  Core()->GetLanguage()->GetString(0x81, 0x01, &l_csString);
  l_stColumn.pszText = LPWSTR(LPCWSTR(l_csString));
  listCtrlPtr->InsertColumn(1, &l_stColumn);
  l_stColumn.cx = l_intListCtrlSize;
  Core()->GetLanguage()->GetString(0x81, 0x02, &l_csString);
  l_stColumn.pszText = LPWSTR(LPCWSTR(l_csString));
  listCtrlPtr->InsertColumn(2, &l_stColumn);
  l_stColumn.cx = l_mfcRect.Width() - (l_intListCtrlSize * 3);
  Core()->GetLanguage()->GetString(0x81, 0x03, &l_csString);
  l_stColumn.pszText = LPWSTR(LPCWSTR(l_csString));
  listCtrlPtr->InsertColumn(3, &l_stColumn);
}

void SchedulesContainer::SetColumnsWidth(LPELISTCTRL listCtrlPtr, int l_intWidth) {
  int l_intListCtrlSize = l_intWidth / 4;
  listCtrlPtr->SetColumnWidth(0, l_intListCtrlSize);
  listCtrlPtr->SetColumnWidth(1, l_intListCtrlSize);
  listCtrlPtr->SetColumnWidth(2, l_intListCtrlSize);
  listCtrlPtr->SetColumnWidth(3, l_intWidth - (l_intListCtrlSize * 3));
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
