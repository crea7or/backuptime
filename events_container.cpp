// Document modified at : Sunday, January 12, 2003 01:55:23 AM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"

#include "events_container.h"

#include "event_time_dialog.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

EventsContainer::EventsContainer() {
}

EventsContainer::~EventsContainer() {
}

LPENTRY EventsContainer::GetNew(const TYPE_ENTRY entryType) {
  LPENTRY entryPtr = NULL;
  switch (entryType) {
    case TYPE_EVENT_SYSTEM:
      entryPtr = new EventSystem;
      break;
    case TYPE_EVENT_TIME:
      entryPtr = new EventTime;
      break;
    case TYPE_EVENT_DEVICE:
      entryPtr = new EventDevice;
      break;
  }
  return entryPtr;
}

void EventsContainer::AddListCtrlColumns(CEListCtrl* listCtrlPtr, const BOOL twoColumns) {
  AbstractContainer::AddListCtrlColumns(listCtrlPtr);
  int l_intListCtrlSize;
  CRect l_mfcRect;
  listCtrlPtr->GetClientRect(l_mfcRect);
  if (twoColumns) {
    l_intListCtrlSize = l_mfcRect.Width() / 3;
  } else {
    l_intListCtrlSize = l_mfcRect.Width() / 4;
  }
  CString l_csString;
  LVCOLUMN l_stColumn;
  l_stColumn.mask = LVCF_TEXT | LVCF_WIDTH;
  l_stColumn.cx = l_intListCtrlSize;
  Core()->GetLanguage()->GetString(0x84, 0x00, &l_csString);
  l_stColumn.pszText = LPWSTR(LPCWSTR(l_csString));
  listCtrlPtr->InsertColumn(0, &l_stColumn);
  if (!twoColumns) {
    l_stColumn.cx = l_intListCtrlSize;
  } else {
    l_stColumn.cx = l_mfcRect.Width() - l_intListCtrlSize;
  }
  Core()->GetLanguage()->GetString(0x84, 0x01, &l_csString);
  l_stColumn.pszText = LPWSTR(LPCWSTR(l_csString));
  listCtrlPtr->InsertColumn(1, &l_stColumn);
  if (!twoColumns) {
    l_stColumn.cx = l_mfcRect.Width() - (l_intListCtrlSize * 2);
    Core()->GetLanguage()->GetString(0x84, 0x02, &l_csString);
    l_stColumn.pszText = LPWSTR(LPCWSTR(l_csString));
    listCtrlPtr->InsertColumn(2, &l_stColumn);
  }
}

void EventsContainer::SetColumnsWidth(LPELISTCTRL listCtrlPtr, int l_intWidth) {
  int listCtrlSize = l_intWidth / 3;
  listCtrlPtr->SetColumnWidth(0, listCtrlSize);
  listCtrlPtr->SetColumnWidth(1, l_intWidth - listCtrlSize);
}

BOOL EventsContainer::Check(const EVENT_DATA& eventData, EVENT_RESULT& triggerResult, Event** matched, CompactTime* previous) {
  if (matched) {
    *matched = nullptr;
  }
  BOOL result = FALSE;
  LPEVENT eventPtr = dynamic_cast<LPEVENT>(GetFirstEntry());
  while (eventPtr != NULL) {
    if (eventPtr->GetType() == eventData.type) {
      triggerResult.Reset();
      const CompactTime old_activation = eventPtr->GetLastActivationTime();
      result = eventPtr->Check(eventData, triggerResult);
      if (result) {
        if (matched) {
          *matched = eventPtr;
        }
        if (previous) {
          *previous = old_activation;
        }
        // event triggered
        break;
      }
    }
    eventPtr = dynamic_cast<LPEVENT>(GetNextEntry());
  }
  return result;
}
