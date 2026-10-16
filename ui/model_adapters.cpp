#include "stdafx.h"

// Legacy MFC facades forward presentation/editing here during extraction.
#include <utility>
#include <vector>

#include "../abstract_container.h"
#include "../action.h"
#include "../action_7zip.h"
#include "../action_7zip_dialog.h"
#include "../action_copy.h"
#include "../action_copy_dialog.h"
#include "../action_delete.h"
#include "../action_delete_dialog.h"
#include "../action_execute.h"
#include "../action_execute_dialog.h"
#include "../action_pause.h"
#include "../action_pause_dialog.h"
#include "../action_play_sound.h"
#include "../action_play_sound_dialog.h"
#include "../action_power.h"
#include "../action_power_dialog.h"
#include "../action_show_message.h"
#include "../action_show_message_dialog.h"
#include "../action_sync.h"
#include "../action_sync_dialog.h"
#include "../actions_container.h"
#include "../advanced_filter.h"
#include "../entry.h"
#include "../event.h"
#include "../event_device.h"
#include "../event_device_dialog.h"
#include "../event_system.h"
#include "../event_time.h"
#include "../event_time_dialog.h"
#include "../events_container.h"
#include "../files_folder.h"
#include "../filter_dialog.h"
#include "../filters_container.h"
#include "../folder_custom.h"
#include "../folder_custom_dialog.h"
#include "../folder_dialog.h"
#include "../folder_dynamic.h"
#include "../folder_dynamic_dialog.h"
#include "../folders_container.h"
#include "../name_filter.h"
#include "../schedule.h"
#include "../schedule_dialog.h"
#include "../schedules_container.h"

int Entry::GetListItem() {
  return ui_state_.row;
}

void Entry::SetListItem(const int l_intListItem) {
  ui_state_.row = l_intListItem;
}

LPCWSTR Entry::GetItemName() {
  return itemName.GetString();
}

void AbstractContainer::AddListCtrlColumns(LPELISTCTRL listCtrlPtr, const BOOL twoColumns) {
  m_boolTwoColumns = twoColumns;
  listCtrlPtr->CtrlSetContainer(this);

  DWORD l_dwordFlags = LVS_EX_FULLROWSELECT;
  if (Core()->GetInterfaceSet()->listCtrlGrid) {
    l_dwordFlags |= LVS_EX_GRIDLINES;
  }
  listCtrlPtr->SetExtendedStyle(l_dwordFlags);
  listCtrlPtr->SetImageList(Core()->GetImages()->GetSmallImagesList(), LVSIL_SMALL);
}

void AbstractContainer::AddItemsToListCtrl(const LPELISTCTRL listCtrlPtr, const BOOL l_boolOnlyNew) {
  listCtrlPtr->CtrlSetContainer(this);
  int l_intSize = GetEntriesCount();
  LPENTRY entryPtr;
  for (int cnt = 0; cnt < l_intSize; cnt++) {
    entryPtr = entries[cnt].get();
    if (l_boolOnlyNew) {
      if (entryPtr->GetListItem() == -1) {
        listCtrlPtr->CtrlAddItem(entryPtr);
      }
    } else {
      listCtrlPtr->CtrlAddItem(entryPtr);
    }
  }
}

BOOL AbstractContainer::EditEntry(const LPELISTCTRL listCtrlPtr, DWORD l_dwordValue) {
  BOOL result = FALSE;
  LPENTRY entryPtr = GetEntryFromList(listCtrlPtr);
  if (entryPtr != NULL) {
    if (entryPtr->Edit(l_dwordValue)) {
      listCtrlPtr->RedrawItems(0, listCtrlPtr->GetItemCount());
    }
  }
  return result;
}

int AbstractContainer::AddNew(const TYPE_ENTRY entryType, DWORD l_dwordValue, const LPELISTCTRL listCtrlPtr) {
  int l_intReturn = -1;
  LPENTRY entryPtr = GetNew(entryType);
  if (entryPtr != NULL) {
    if (entryPtr->Edit(l_dwordValue)) {
      l_intReturn = AddAndList(entryPtr, listCtrlPtr);
    } else {
      delete entryPtr;
    }
  }
  return l_intReturn;
}

int AbstractContainer::AddAndList(const LPENTRY entryPtr, const LPELISTCTRL listCtrlPtr) {
  int l_intReturn = -1;
  l_intReturn = AddEntry(entryPtr);
  if (listCtrlPtr != NULL) {
    listCtrlPtr->CtrlAddItem(entryPtr);
    listCtrlPtr->MakeLastVisible();
  }
  return l_intReturn;
}

BOOL AbstractContainer::AddNewCopy(const LPENTRY entryPtr, const LPELISTCTRL listCtrlPtr) {
  BOOL result = FALSE;
  CString l_csText;
  LPENTRY lp_ceNewEntry = entryPtr->GetNewCopy();
  if (lp_ceNewEntry)
    lp_ceNewEntry->service_action_id.clear();
  if (lp_ceNewEntry != NULL) {
    Core()->GetLanguage()->GetString(0x00, 0x27, &l_csText);
    l_csText += _T( " " );
    l_csText += lp_ceNewEntry->GetAlias();
    lp_ceNewEntry->SetAlias(l_csText);
    if (lp_ceNewEntry->Edit()) {
      AddAndList(lp_ceNewEntry, listCtrlPtr);
      result = TRUE;
    } else {
      delete lp_ceNewEntry;
    }
  }
  return result;
}

BOOL AbstractContainer::DeleteEntryPlus(const LPELISTCTRL listCtrlPtr) {
  BOOL l_boolReturn = FALSE;
  LPENTRY entryPtr = GetEntryFromList(listCtrlPtr);
  CString l_csLogText, l_csText;
  if (entryPtr != NULL) {
    Core()->GetLanguage()->GetString(0x01, 0x01, &l_csText);
    l_csLogText.Format(l_csText, entryPtr->GetItemName(), entryPtr->GetAlias());
    if (Core()->GetLanguage()->Question(l_csLogText)) {
      listCtrlPtr->CtrlDeleteItem(entryPtr);
      DeleteEntry(entryPtr);
      l_boolReturn = TRUE;
    }
  } else {
    Core()->GetLanguage()->Warning(0x05);
  }
  return l_boolReturn;
}

BOOL AbstractContainer::IsSelectedReadOnly(const LPELISTCTRL listCtrlPtr) {
  BOOL l_boolReturn = TRUE;
  LPENTRY entryPtr = GetEntryFromList(listCtrlPtr);
  if (entryPtr != NULL) {
    l_boolReturn = entryPtr->IsReadOnly();
  }
  return l_boolReturn;
}

LPENTRY AbstractContainer::GetEntryFromList(const LPELISTCTRL listCtrlPtr) {
  LPENTRY entryPtr = NULL;
  int l_intListItem;
  if (listCtrlPtr->GetSelectedItem(l_intListItem) == 1) {
    entryPtr = reinterpret_cast<LPENTRY>(listCtrlPtr->GetItemData(l_intListItem));
  }
  return entryPtr;
}

LPCWSTR AbstractContainer::GetEntrysNamesList() {
  m_csEntrysNamesList.Empty();
  LPENTRY entryPtr;
  entryPtr = GetFirstEntry();
  while (entryPtr != NULL) {
    if (!m_csEntrysNamesList.IsEmpty()) {
      m_csEntrysNamesList += _T( ", " );
    }
    m_csEntrysNamesList += entryPtr->GetAlias();
    entryPtr = GetNextEntry();
  }
  return m_csEntrysNamesList;
}

BOOL Action::GetListDispInfo(LVITEM* listItemPtr) {
  BOOL result = TRUE;
  if (listItemPtr->mask & LVIF_TEXT) {
    switch (listItemPtr->iSubItem) {
      case 0:  // Title
        listItemPtr->pszText = LPWSTR(LPCWSTR(alias));
        break;
      default:
        listItemPtr->pszText = LPWSTR(LPCWSTR(description));
    }
  }
  if (listItemPtr->mask & LVIF_IMAGE) {
    listItemPtr->iImage = GetImage();
  }
  return result;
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

BOOL Event::GetListDispInfo(LVITEM* listItemPtr) {
  BOOL result = FALSE;
  if (listItemPtr->mask & LVIF_TEXT) {
    switch (listItemPtr->iSubItem) {
      case 0:  // Title
        listItemPtr->pszText = LPWSTR(LPCWSTR(alias));
        break;
      case 1:  // Descr
        listItemPtr->pszText = LPWSTR(LPCWSTR(description));
        break;
    }
  }
  return result;
}

int EventTime::GetImage() {
  return ICON_EVENT_TIME;
}

BOOL EventTime::GetListDispInfo(LVITEM* listItemPtr) {
  BOOL result = FALSE;
  result = Event::GetListDispInfo(listItemPtr);
  if (listItemPtr->mask & LVIF_IMAGE) {
    listItemPtr->iImage = GetImage();
  }
  return result;
}

BOOL EventTime::Edit(DWORD) {
  BOOL result = FALSE;
  EventTimeDialog l_mfcDiaog(this);
  if (l_mfcDiaog.DoModal() == IDOK) {
    result = TRUE;
  }
  return result;
}

int EventDevice::GetImage() {
  return ICON_EVENT_DEVICE;
}

BOOL EventDevice::GetListDispInfo(LVITEM* listItemPtr) {
  BOOL result = FALSE;
  result = Event::GetListDispInfo(listItemPtr);
  if (listItemPtr->mask & LVIF_IMAGE) {
    listItemPtr->iImage = GetImage();
  }
  return result;
}

BOOL EventDevice::Edit(DWORD) {
  BOOL result = FALSE;
  EventDeviceDialog l_mfcDiaog(this);
  if (l_mfcDiaog.DoModal() == IDOK) {
    result = TRUE;
  }
  return result;
}

int EventSystem::GetImage() {
  return ICON_EVENT_SYSTEM;
}

BOOL EventSystem::GetListDispInfo(LVITEM* listItemPtr) {
  BOOL result = FALSE;
  result = Event::GetListDispInfo(listItemPtr);
  if (listItemPtr->mask & LVIF_IMAGE) {
    listItemPtr->iImage = GetImage();
  }
  return result;
}

int FilesFolder::GetImage() {
  return ICON_FOLDER;
}

BOOL FilesFolder::GetListDispInfo(LVITEM* listItemPtr) {
  BOOL result = TRUE;
  if (listItemPtr->mask & LVIF_TEXT) {
    switch (listItemPtr->iSubItem) {
      case 0:  // Title
        listItemPtr->pszText = LPWSTR(GetAlias());
        break;
      case 1:  // Filters
        listItemPtr->pszText = LPWSTR(m_ceFilters.GetEntrysNamesList());
        break;
      case 2:  // Size
        listItemPtr->pszText = LPWSTR(LPCWSTR(info));
        break;
    }
  }
  if (listItemPtr->mask & LVIF_IMAGE) {
    listItemPtr->iImage = GetImage();
  }
  return result;
}

BOOL FilesFolder::Edit(DWORD l_dwordValue) {
  BOOL result = FALSE;
  if (l_dwordValue == 0) {
    FolderDialog l_ceDlg(this);
    if (l_ceDlg.DoModal() == IDOK) {
      result = TRUE;
    }
  } else if (l_dwordValue == 1) {
    CString l_csFolder;
    if (CEFile::PickTheFolder(AfxGetMainWnd(), &l_csFolder)) {
      SetAlias(l_csFolder);
      result = TRUE;
    }
  }
  Calculate();
  /*	CEFolderDlg l_mfcDlg( this );
    if ( l_mfcDlg.DoModal() == IDOK )
    {
      result = TRUE;
    }*/
  return result;
}

int FolderDynamic::GetImage() {
  return ICON_FOLDER_DYNAMIC;
}

BOOL FolderDynamic::Edit(DWORD l_dwordValue) {
  BOOL result = FALSE;
  CEDialog* dialogPtr = NULL;
  if (l_dwordValue == 0) {
    dialogPtr = new FolderDialog(this);
  } else if (l_dwordValue == 1) {
    dialogPtr = new FolderDynamicDialog(this);
  }
  if (dialogPtr != NULL) {
    if (dialogPtr->DoModal() == IDOK) {
      result = TRUE;
    }
    delete dialogPtr;
    Calculate();
  }
  return result;
}

int FolderCustom::GetImage() {
  return ICON_FOLDER_CUSTOM;
}

BOOL FolderCustom::Edit(DWORD l_dwordValue) {
  BOOL result = FALSE;
  CEDialog* dialogPtr = NULL;
  if (l_dwordValue == 0) {
    dialogPtr = new FolderDialog(this);
  } else if (l_dwordValue == 1) {
    dialogPtr = new FolderCustomDialog(this);
  }
  if (dialogPtr != NULL) {
    if (dialogPtr->DoModal() == IDOK) {
      result = TRUE;
    }
    delete dialogPtr;
    Calculate();
  }
  return result;
}

int Filter::GetImage() {
  return ICON_FILTER;
}

BOOL Filter::GetListDispInfo(LVITEM* listItemPtr) {
  BOOL result = TRUE;
  if (listItemPtr->mask & LVIF_TEXT) {
    switch (listItemPtr->iSubItem) {
      case 0:
        listItemPtr->pszText = LPWSTR(LPCWSTR(alias));
        break;
    }
  }
  if (listItemPtr->mask & LVIF_IMAGE) {
    listItemPtr->iImage = GetImage();
  }
  return result;
}

BOOL Filter::Edit(DWORD) {
  BOOL result = FALSE;
  FilterDialog l_mfcDialog(this);
  if (l_mfcDialog.DoModal() == IDOK) {
    result = TRUE;
  }
  return result;
}

BOOL ActionCopy::Edit(DWORD) {
  const ProgressBinding progress = CaptureProgress();
  ActionCopy draft(*this);
  if (RunCopyEditor(&draft) != IDOK)
    return FALSE;
  *this = draft;
  RestoreProgress(progress);
  return TRUE;
}

INT_PTR ActionCopy::RunCopyEditor(ActionCopy* draft) {
  ActionCopyDialog dialog(draft);
  return dialog.DoModal();
}

BOOL Action7zip::Edit(DWORD) {
  const ProgressBinding progress = CaptureProgress();
  Action7zip draft(*this);
  if (RunArchiveEditor(&draft) != IDOK)
    return FALSE;
  *this = draft;
  RestoreProgress(progress);
  return TRUE;
}

INT_PTR Action7zip::RunArchiveEditor(Action7zip* draft) {
  Action7zipDialog dialog(draft);
  return dialog.DoModal();
}

BOOL ActionDelete::Edit(DWORD) {
  ActionDelete draft;
  draft = *this;
  if (RunDeleteEditor(&draft) != IDOK)
    return FALSE;
  *this = draft;
  return TRUE;
}

INT_PTR ActionDelete::RunDeleteEditor(ActionDelete* draft) {
  ActionDeleteDialog dialog(draft);
  return dialog.DoModal();
}

BOOL ActionSync::Edit(DWORD) {
  const ProgressBinding progress = CaptureProgress();
  ActionSync draft(*this);
  if (RunEditor(&draft) != IDOK || !draft.HasSingleFolderPair()) {
    return FALSE;
  }
  *this = draft;
  RestoreProgress(progress);
  return TRUE;
}

INT_PTR ActionSync::RunEditor(ActionSync* draft) {
  ActionSyncDialog dialog(draft);
  return dialog.DoModal();
}

BOOL ActionExecute::Edit(DWORD) {
  BOOL result = FALSE;
  ActionExecuteDialog l_mfcDialog(this);
  if (l_mfcDialog.DoModal() == IDOK) {
    result = TRUE;
  }
  return result;
}

BOOL ActionPlaySound::Edit(DWORD) {
  BOOL result = FALSE;
  ActionPlaySoundDialog l_mfcDialog(this);
  if (l_mfcDialog.DoModal() == IDOK) {
    result = TRUE;
  }
  return result;
}

BOOL ActionShowMessage::Edit(DWORD) {
  BOOL result = FALSE;
  ActionShowMessageDialog l_mfcDialog(this);
  if (l_mfcDialog.DoModal() == IDOK) {
    result = TRUE;
  }
  return result;
}

BOOL ActionPause::Edit(DWORD) {
  BOOL result = FALSE;
  ActionPauseDialog l_mfcDialog(this);
  if (l_mfcDialog.DoModal() == IDOK) {
    result = TRUE;
  }
  return result;
}

BOOL ActionPower::Edit(DWORD) {
  BOOL result = FALSE;
  ActionPowerDialog l_mfcDialog(this);
  if (l_mfcDialog.DoModal() == IDOK) {
    result = TRUE;
  }
  return result;
}

void ActionsContainer::AddListCtrlColumns(CEListCtrl* listCtrlPtr, const BOOL twoColumns) {
  AbstractContainer::AddListCtrlColumns(listCtrlPtr, twoColumns);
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
  Core()->GetLanguage()->GetString(0x82, 0x00, &l_csString);
  l_stColumn.pszText = LPWSTR(LPCWSTR(l_csString));
  listCtrlPtr->InsertColumn(0, &l_stColumn);

  l_stColumn.cx = l_mfcRect.Width() - l_intListCtrlSize;
  Core()->GetLanguage()->GetString(0x82, 0x01, &l_csString);
  l_stColumn.pszText = LPWSTR(LPCWSTR(l_csString));
  listCtrlPtr->InsertColumn(1, &l_stColumn);
}

void ActionsContainer::SetColumnsWidth(LPELISTCTRL listCtrlPtr, int l_intWidth) {
  int l_intListCtrlSize;
  if (m_boolTwoColumns) {
    l_intListCtrlSize = l_intWidth / 3;
  } else {
    l_intListCtrlSize = l_intWidth / 4;
  }

  listCtrlPtr->SetColumnWidth(0, l_intListCtrlSize);
  listCtrlPtr->SetColumnWidth(1, l_intWidth - l_intListCtrlSize);
}

void ActionsContainer::MoveUpAction(const LPELISTCTRL listCtrlPtr) {
  LPENTRY entryPtr = GetEntryFromList(listCtrlPtr);
  if (entryPtr != NULL) {
    int index = SearchBy(entryPtr);
    if (index > 0) {
      std::swap(entries[index - 1], entries[index]);
      listCtrlPtr->CtrlMoveUpItem(entryPtr);
    }
  }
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

void FoldersContainer::AddListCtrlColumns(LPELISTCTRL listCtrlPtr, const BOOL) {
  AbstractContainer::AddListCtrlColumns(listCtrlPtr);

  int l_intListCtrlSize, l_intWidth;
  CRect l_mfcRect;
  listCtrlPtr->GetClientRect(l_mfcRect);
  l_intWidth = l_mfcRect.Width();
  l_intListCtrlSize = l_intWidth / 5;

  CString l_csString;
  LVCOLUMN l_stColumn;
  l_stColumn.mask = LVCF_TEXT | LVCF_WIDTH;
  l_stColumn.cx = l_intListCtrlSize * 3;
  Core()->GetLanguage()->GetString(0x85, 0x00, &l_csString);
  l_stColumn.pszText = LPWSTR(LPCWSTR(l_csString));
  listCtrlPtr->InsertColumn(0, &l_stColumn);

  l_stColumn.cx = l_intListCtrlSize;
  Core()->GetLanguage()->GetString(0x85, 0x01, &l_csString);
  l_stColumn.pszText = LPWSTR(LPCWSTR(l_csString));
  listCtrlPtr->InsertColumn(1, &l_stColumn);

  l_stColumn.cx = l_mfcRect.Width() - (l_intListCtrlSize * 4);
  Core()->GetLanguage()->GetString(0x85, 0x02, &l_csString);
  l_stColumn.pszText = LPWSTR(LPCWSTR(l_csString));
  listCtrlPtr->InsertColumn(2, &l_stColumn);

  SetColumnsWidth(listCtrlPtr, l_intWidth);
}

void FoldersContainer::SetColumnsWidth(LPELISTCTRL listCtrlPtr, int l_intWidth) {
  int l_intListCtrlSize, l_intNewWidth;
  l_intNewWidth = l_intWidth - 64;
  l_intListCtrlSize = l_intNewWidth / 4;
  listCtrlPtr->SetColumnWidth(0, (l_intListCtrlSize * 3));
  listCtrlPtr->SetColumnWidth(1, (l_intNewWidth - (l_intListCtrlSize * 3)));
  listCtrlPtr->SetColumnWidth(2, 64);
}

void FiltersContainer::AddListCtrlColumns(CEListCtrl* listCtrlPtr, const BOOL /*twoColumns*/) {
  AbstractContainer::AddListCtrlColumns(listCtrlPtr);

  int l_intListCtrlSize;
  CRect l_mfcRect;
  listCtrlPtr->GetClientRect(l_mfcRect);
  l_intListCtrlSize = l_mfcRect.Width();

  CString l_csString;
  LVCOLUMN l_stColumn;
  l_stColumn.mask = LVCF_TEXT | LVCF_WIDTH;
  l_stColumn.cx = l_intListCtrlSize;
  Core()->GetLanguage()->GetString(0x86, 0x00, &l_csString);
  l_stColumn.pszText = LPWSTR(LPCWSTR(l_csString));
  listCtrlPtr->InsertColumn(0, &l_stColumn);
}

void FiltersContainer::SetColumnsWidth(LPELISTCTRL listCtrlPtr, int l_intWidth) {
  listCtrlPtr->SetColumnWidth(0, l_intWidth);
}

int FiltersContainer::AddNew(const TYPE_ENTRY entryType, const DWORD l_dwordValue, const LPELISTCTRL listCtrlPtr) {
  int l_intReturn = -1;
  if (entryType == TYPE_FILTER) {
    LPFILTER lp_ceFilter = new Filter;
    FilterDialog l_mfcDialog(lp_ceFilter);
    if (l_mfcDialog.DoModal() == IDOK) {
      if (SearchBy(lp_ceFilter->GetAlias()) != -1) {
        Core()->GetLanguage()->Warning(0x06, lp_ceFilter->GetAlias());
        delete lp_ceFilter;
        lp_ceFilter = NULL;
      } else {
        l_intReturn = AddAndList(lp_ceFilter, listCtrlPtr);
      }
    } else {
      delete lp_ceFilter;
      lp_ceFilter = NULL;
    }
  } else {
    l_intReturn = AbstractContainer::AddNew(entryType, l_dwordValue, listCtrlPtr);
  }
  return l_intReturn;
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

int Action::GetImage() {
  return ICON_ACTION;
}

BOOL EventSystem::Edit(DWORD) {
  return FALSE;
}
