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
  return ui_state_.row_;
}

void Entry::SetListItem(const int list_item) {
  ui_state_.row_ = list_item;
}

LPCWSTR Entry::GetItemName() {
  return item_name_.GetString();
}

void AbstractContainer::AddListCtrlColumns(CEListCtrlPointer list_ctrl, const BOOL two_columns) {
  two_columns_ = two_columns;
  list_ctrl->CtrlSetContainer(this);

  DWORD flags = LVS_EX_FULLROWSELECT;
  if (Core()->GetInterfaceSet()->list_grid_) {
    flags |= LVS_EX_GRIDLINES;
  }
  list_ctrl->SetExtendedStyle(flags);
  list_ctrl->SetImageList(Core()->GetImages()->GetSmallImagesList(), LVSIL_SMALL);
}

void AbstractContainer::AddItemsToListCtrl(const CEListCtrlPointer list_ctrl, const BOOL only_new) {
  list_ctrl->CtrlSetContainer(this);
  int size = GetEntriesCount();
  EntryPointer entry;
  for (int cnt = 0; cnt < size; cnt++) {
    entry = entries_[cnt].get();
    if (only_new) {
      if (entry->GetListItem() == -1) {
        list_ctrl->CtrlAddItem(entry);
      }
    } else {
      list_ctrl->CtrlAddItem(entry);
    }
  }
}

BOOL AbstractContainer::EditEntry(const CEListCtrlPointer list_ctrl, DWORD value) {
  BOOL result = FALSE;
  EntryPointer entry = GetEntryFromList(list_ctrl);
  if (entry != NULL) {
    if (entry->Edit(value)) {
      list_ctrl->RedrawItems(0, list_ctrl->GetItemCount());
    }
  }
  return result;
}

int AbstractContainer::AddNew(const EntryType entry_type, DWORD value, const CEListCtrlPointer list_ctrl) {
  int result = -1;
  EntryPointer entry = GetNew(entry_type);
  if (entry != NULL) {
    if (entry->Edit(value)) {
      result = AddAndList(entry, list_ctrl);
    } else {
      delete entry;
    }
  }
  return result;
}

int AbstractContainer::AddAndList(const EntryPointer entry, const CEListCtrlPointer list_ctrl) {
  int result = -1;
  result = AddEntry(entry);
  if (list_ctrl != NULL) {
    list_ctrl->CtrlAddItem(entry);
    list_ctrl->MakeLastVisible();
  }
  return result;
}

BOOL AbstractContainer::AddNewCopy(const EntryPointer entry, const CEListCtrlPointer list_ctrl) {
  BOOL result = FALSE;
  CString text;
  EntryPointer new_entry = entry->GetNewCopy();
  if (new_entry)
    new_entry->service_action_id_.clear();
  if (new_entry != NULL) {
    Core()->GetLanguage()->GetString(LNG_MESSAGE_COPY_OF, &text);
    text += _T( " " );
    text += new_entry->GetAlias();
    new_entry->SetAlias(text);
    if (new_entry->Edit()) {
      AddAndList(new_entry, list_ctrl);
      result = TRUE;
    } else {
      delete new_entry;
    }
  }
  return result;
}

BOOL AbstractContainer::DeleteEntryPlus(const CEListCtrlPointer list_ctrl) {
  BOOL success = FALSE;
  EntryPointer entry = GetEntryFromList(list_ctrl);
  CString log_text, text;
  if (entry != NULL) {
    Core()->GetLanguage()->GetString(LNG_QUESTION_DELETE, &text);
    log_text.Format(text, entry->GetItemName(), entry->GetAlias());
    if (Core()->GetLanguage()->Question(log_text)) {
      list_ctrl->CtrlDeleteItem(entry);
      DeleteEntry(entry);
      success = TRUE;
    }
  } else {
    Core()->GetLanguage()->Warning(LNG_MESSAGE_NO_ITEMS_SELECTED);
  }
  return success;
}

BOOL AbstractContainer::IsSelectedReadOnly(const CEListCtrlPointer list_ctrl) {
  BOOL success = TRUE;
  EntryPointer entry = GetEntryFromList(list_ctrl);
  if (entry != NULL) {
    success = entry->IsReadOnly();
  }
  return success;
}

EntryPointer AbstractContainer::GetEntryFromList(const CEListCtrlPointer list_ctrl) {
  EntryPointer entry = NULL;
  int list_item;
  if (list_ctrl->GetSelectedItem(list_item) == 1) {
    entry = reinterpret_cast<EntryPointer>(list_ctrl->GetItemData(list_item));
  }
  return entry;
}

LPCWSTR AbstractContainer::GetEntrysNamesList() {
  entry_names_.Empty();
  EntryPointer entry;
  entry = GetFirstEntry();
  while (entry != NULL) {
    if (!entry_names_.IsEmpty()) {
      entry_names_ += _T( ", " );
    }
    entry_names_ += entry->GetAlias();
    entry = GetNextEntry();
  }
  return entry_names_;
}

BOOL Action::GetListDispInfo(LVITEM* list_item) {
  BOOL result = TRUE;
  if (list_item->mask & LVIF_TEXT) {
    switch (list_item->iSubItem) {
      case 0:  // Title
        list_item->pszText = LPWSTR(LPCWSTR(alias_));
        break;
      default:
        list_item->pszText = LPWSTR(LPCWSTR(description_));
    }
  }
  if (list_item->mask & LVIF_IMAGE) {
    list_item->iImage = GetImage();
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

BOOL Schedule::GetListDispInfo(LVITEM* list_item) {
  BOOL result = FALSE;
  if (list_item->mask & LVIF_TEXT) {
    switch (list_item->iSubItem) {
      case 0:  // Title
        list_item->pszText = LPWSTR(LPCWSTR(alias_));
        break;
      case 1:  // Actions
        list_item->pszText = LPWSTR(actions_.GetEntrysNamesList());
        break;
      case 2:  // Events
        list_item->pszText = LPWSTR(events_.GetEntrysNamesList());
        break;
      case 3:
        list_item->pszText = LPWSTR(LPCWSTR(info_));
    }
  }
  if (list_item->mask & LVIF_IMAGE) {
    list_item->iImage = GetImage();
  }
  return result;
}

BOOL Schedule::Edit(DWORD) {
  Schedule working_copy(*this);
  using Binding = AdvancedFilter::ProgressBinding;
  std::vector<std::pair<Binding, Binding>> origins;
  for (int i = 0; i < actions_.GetEntriesCount(); ++i) {
    AdvancedFilter* original = dynamic_cast<AdvancedFilter*>(actions_.GetEntry(i));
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
      dynamic_cast<AdvancedFilter*>(actions_.GetEntry(survivor.first))->RestoreProgress(survivor.second);
    }
    return TRUE;
  }
  return FALSE;
}

INT_PTR Schedule::RunEditor(Schedule* working_copy) {
  ScheduleDialog dialog(working_copy);
  return dialog.DoModal();
}

BOOL Event::GetListDispInfo(LVITEM* list_item) {
  BOOL result = FALSE;
  if (list_item->mask & LVIF_TEXT) {
    switch (list_item->iSubItem) {
      case 0:  // Title
        list_item->pszText = LPWSTR(LPCWSTR(alias_));
        break;
      case 1:  // Descr
        list_item->pszText = LPWSTR(LPCWSTR(description_));
        break;
    }
  }
  return result;
}

int EventTime::GetImage() {
  return ICON_EVENT_TIME;
}

BOOL EventTime::GetListDispInfo(LVITEM* list_item) {
  BOOL result = FALSE;
  result = Event::GetListDispInfo(list_item);
  if (list_item->mask & LVIF_IMAGE) {
    list_item->iImage = GetImage();
  }
  return result;
}

BOOL EventTime::Edit(DWORD) {
  BOOL result = FALSE;
  EventTimeDialog dialog(this);
  if (dialog.DoModal() == IDOK) {
    result = TRUE;
  }
  return result;
}

int EventDevice::GetImage() {
  return ICON_EVENT_DEVICE;
}

BOOL EventDevice::GetListDispInfo(LVITEM* list_item) {
  BOOL result = FALSE;
  result = Event::GetListDispInfo(list_item);
  if (list_item->mask & LVIF_IMAGE) {
    list_item->iImage = GetImage();
  }
  return result;
}

BOOL EventDevice::Edit(DWORD) {
  BOOL result = FALSE;
  EventDeviceDialog dialog(this);
  if (dialog.DoModal() == IDOK) {
    result = TRUE;
  }
  return result;
}

int EventSystem::GetImage() {
  return ICON_EVENT_SYSTEM;
}

BOOL EventSystem::GetListDispInfo(LVITEM* list_item) {
  BOOL result = FALSE;
  result = Event::GetListDispInfo(list_item);
  if (list_item->mask & LVIF_IMAGE) {
    list_item->iImage = GetImage();
  }
  return result;
}

int FilesFolder::GetImage() {
  return ICON_FOLDER;
}

BOOL FilesFolder::GetListDispInfo(LVITEM* list_item) {
  BOOL result = TRUE;
  if (list_item->mask & LVIF_TEXT) {
    switch (list_item->iSubItem) {
      case 0:  // Title
        list_item->pszText = LPWSTR(GetAlias());
        break;
      case 1:  // Filters
        list_item->pszText = LPWSTR(filters_.GetEntrysNamesList());
        break;
      case 2:  // Size
        list_item->pszText = LPWSTR(LPCWSTR(info_));
        break;
    }
  }
  if (list_item->mask & LVIF_IMAGE) {
    list_item->iImage = GetImage();
  }
  return result;
}

BOOL FilesFolder::Edit(DWORD value) {
  BOOL result = FALSE;
  if (value == 0) {
    FolderDialog dlg(this);
    if (dlg.DoModal() == IDOK) {
      result = TRUE;
    }
  } else if (value == 1) {
    CString folder;
    if (CEFile::PickTheFolder(AfxGetMainWnd(), &folder)) {
      SetAlias(folder);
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

BOOL FolderDynamic::Edit(DWORD value) {
  BOOL result = FALSE;
  CEDialog* dialog = NULL;
  if (value == 0) {
    dialog = new FolderDialog(this);
  } else if (value == 1) {
    dialog = new FolderDynamicDialog(this);
  }
  if (dialog != NULL) {
    if (dialog->DoModal() == IDOK) {
      result = TRUE;
    }
    delete dialog;
    Calculate();
  }
  return result;
}

int FolderCustom::GetImage() {
  return ICON_FOLDER_CUSTOM;
}

BOOL FolderCustom::Edit(DWORD value) {
  BOOL result = FALSE;
  CEDialog* dialog = NULL;
  if (value == 0) {
    dialog = new FolderDialog(this);
  } else if (value == 1) {
    dialog = new FolderCustomDialog(this);
  }
  if (dialog != NULL) {
    if (dialog->DoModal() == IDOK) {
      result = TRUE;
    }
    delete dialog;
    Calculate();
  }
  return result;
}

int Filter::GetImage() {
  return ICON_FILTER;
}

BOOL Filter::GetListDispInfo(LVITEM* list_item) {
  BOOL result = TRUE;
  if (list_item->mask & LVIF_TEXT) {
    switch (list_item->iSubItem) {
      case 0:
        list_item->pszText = LPWSTR(LPCWSTR(alias_));
        break;
    }
  }
  if (list_item->mask & LVIF_IMAGE) {
    list_item->iImage = GetImage();
  }
  return result;
}

BOOL Filter::Edit(DWORD) {
  BOOL result = FALSE;
  FilterDialog dialog(this);
  if (dialog.DoModal() == IDOK) {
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
  ActionExecuteDialog dialog(this);
  if (dialog.DoModal() == IDOK) {
    result = TRUE;
  }
  return result;
}

BOOL ActionPlaySound::Edit(DWORD) {
  BOOL result = FALSE;
  ActionPlaySoundDialog dialog(this);
  if (dialog.DoModal() == IDOK) {
    result = TRUE;
  }
  return result;
}

BOOL ActionShowMessage::Edit(DWORD) {
  BOOL result = FALSE;
  ActionShowMessageDialog dialog(this);
  if (dialog.DoModal() == IDOK) {
    result = TRUE;
  }
  return result;
}

BOOL ActionPause::Edit(DWORD) {
  BOOL result = FALSE;
  ActionPauseDialog dialog(this);
  if (dialog.DoModal() == IDOK) {
    result = TRUE;
  }
  return result;
}

BOOL ActionPower::Edit(DWORD) {
  BOOL result = FALSE;
  ActionPowerDialog dialog(this);
  if (dialog.DoModal() == IDOK) {
    result = TRUE;
  }
  return result;
}

void ActionsContainer::AddListCtrlColumns(CEListCtrl* list_ctrl, const BOOL two_columns) {
  AbstractContainer::AddListCtrlColumns(list_ctrl, two_columns);
  int list_ctrl_size;
  CRect rect;
  list_ctrl->GetClientRect(rect);
  if (two_columns) {
    list_ctrl_size = rect.Width() / 3;
  } else {
    list_ctrl_size = rect.Width() / 4;
  }
  CString text;

  LVCOLUMN column;
  column.mask = LVCF_TEXT | LVCF_WIDTH;
  column.cx = list_ctrl_size;
  Core()->GetLanguage()->GetString(LNG_ACTION_COLUMNS_ACTION_ALIAS, &text);
  column.pszText = LPWSTR(LPCWSTR(text));
  list_ctrl->InsertColumn(0, &column);

  column.cx = rect.Width() - list_ctrl_size;
  Core()->GetLanguage()->GetString(LNG_ACTION_COLUMNS_ACTION_DESCRIPTION, &text);
  column.pszText = LPWSTR(LPCWSTR(text));
  list_ctrl->InsertColumn(1, &column);
}

void ActionsContainer::SetColumnsWidth(CEListCtrlPointer list_ctrl, int width) {
  int list_ctrl_size;
  if (two_columns_) {
    list_ctrl_size = width / 3;
  } else {
    list_ctrl_size = width / 4;
  }

  list_ctrl->SetColumnWidth(0, list_ctrl_size);
  list_ctrl->SetColumnWidth(1, width - list_ctrl_size);
}

void ActionsContainer::MoveUpAction(const CEListCtrlPointer list_ctrl) {
  EntryPointer entry = GetEntryFromList(list_ctrl);
  if (entry != NULL) {
    int index = SearchBy(entry);
    if (index > 0) {
      std::swap(entries_[index - 1], entries_[index]);
      list_ctrl->CtrlMoveUpItem(entry);
    }
  }
}

void EventsContainer::AddListCtrlColumns(CEListCtrl* list_ctrl, const BOOL two_columns) {
  AbstractContainer::AddListCtrlColumns(list_ctrl);
  int list_ctrl_size;
  CRect rect;
  list_ctrl->GetClientRect(rect);
  if (two_columns) {
    list_ctrl_size = rect.Width() / 3;
  } else {
    list_ctrl_size = rect.Width() / 4;
  }
  CString text;
  LVCOLUMN column;
  column.mask = LVCF_TEXT | LVCF_WIDTH;
  column.cx = list_ctrl_size;
  Core()->GetLanguage()->GetString(LNG_EVENT_COLUMNS_EVENT_ALIAS, &text);
  column.pszText = LPWSTR(LPCWSTR(text));
  list_ctrl->InsertColumn(0, &column);
  if (!two_columns) {
    column.cx = list_ctrl_size;
  } else {
    column.cx = rect.Width() - list_ctrl_size;
  }
  Core()->GetLanguage()->GetString(LNG_EVENT_COLUMNS_EVENT_INFO, &text);
  column.pszText = LPWSTR(LPCWSTR(text));
  list_ctrl->InsertColumn(1, &column);
  if (!two_columns) {
    column.cx = rect.Width() - (list_ctrl_size * 2);
    Core()->GetLanguage()->GetString(LNG_EVENT_COLUMNS_EVENT_DESCRIPTION, &text);
    column.pszText = LPWSTR(LPCWSTR(text));
    list_ctrl->InsertColumn(2, &column);
  }
}

void EventsContainer::SetColumnsWidth(CEListCtrlPointer list_ctrl, int width) {
  int list_ctrl_size = width / 3;
  list_ctrl->SetColumnWidth(0, list_ctrl_size);
  list_ctrl->SetColumnWidth(1, width - list_ctrl_size);
}

void FoldersContainer::AddListCtrlColumns(CEListCtrlPointer list_ctrl, const BOOL) {
  AbstractContainer::AddListCtrlColumns(list_ctrl);

  int list_ctrl_size, width;
  CRect rect;
  list_ctrl->GetClientRect(rect);
  width = rect.Width();
  list_ctrl_size = width / 5;

  CString text;
  LVCOLUMN column;
  column.mask = LVCF_TEXT | LVCF_WIDTH;
  column.cx = list_ctrl_size * 3;
  Core()->GetLanguage()->GetString(LNG_FOLDER_COLUMNS_FOLDER_NAME, &text);
  column.pszText = LPWSTR(LPCWSTR(text));
  list_ctrl->InsertColumn(0, &column);

  column.cx = list_ctrl_size;
  Core()->GetLanguage()->GetString(LNG_FOLDER_COLUMNS_FILTERS, &text);
  column.pszText = LPWSTR(LPCWSTR(text));
  list_ctrl->InsertColumn(1, &column);

  column.cx = rect.Width() - (list_ctrl_size * 4);
  Core()->GetLanguage()->GetString(LNG_FOLDER_COLUMNS_SIZE, &text);
  column.pszText = LPWSTR(LPCWSTR(text));
  list_ctrl->InsertColumn(2, &column);

  SetColumnsWidth(list_ctrl, width);
}

void FoldersContainer::SetColumnsWidth(CEListCtrlPointer list_ctrl, int width) {
  int list_ctrl_size, new_width;
  new_width = width - 64;
  list_ctrl_size = new_width / 4;
  list_ctrl->SetColumnWidth(0, (list_ctrl_size * 3));
  list_ctrl->SetColumnWidth(1, (new_width - (list_ctrl_size * 3)));
  list_ctrl->SetColumnWidth(2, 64);
}

void FiltersContainer::AddListCtrlColumns(CEListCtrl* list_ctrl, const BOOL /*twoColumns*/) {
  AbstractContainer::AddListCtrlColumns(list_ctrl);

  int list_ctrl_size;
  CRect rect;
  list_ctrl->GetClientRect(rect);
  list_ctrl_size = rect.Width();

  CString text;
  LVCOLUMN column;
  column.mask = LVCF_TEXT | LVCF_WIDTH;
  column.cx = list_ctrl_size;
  Core()->GetLanguage()->GetString(LNG_FILTER_COLUMNS_FILTER_MASK, &text);
  column.pszText = LPWSTR(LPCWSTR(text));
  list_ctrl->InsertColumn(0, &column);
}

void FiltersContainer::SetColumnsWidth(CEListCtrlPointer list_ctrl, int width) {
  list_ctrl->SetColumnWidth(0, width);
}

int FiltersContainer::AddNew(const EntryType entry_type, const DWORD value, const CEListCtrlPointer list_ctrl) {
  int result = -1;
  if (entry_type == TYPE_FILTER) {
    FilterPointer filter = new Filter;
    FilterDialog dialog(filter);
    if (dialog.DoModal() == IDOK) {
      if (SearchBy(filter->GetAlias()) != -1) {
        Core()->GetLanguage()->Warning(LNG_MESSAGE_THE_ITEM_ALREADY_EXIST, filter->GetAlias());
        delete filter;
        filter = NULL;
      } else {
        result = AddAndList(filter, list_ctrl);
      }
    } else {
      delete filter;
      filter = NULL;
    }
  } else {
    result = AbstractContainer::AddNew(entry_type, value, list_ctrl);
  }
  return result;
}

void SchedulesContainer::AddListCtrlColumns(CEListCtrlPointer list_ctrl, const BOOL /*twoColumns*/) {
  AbstractContainer::AddListCtrlColumns(list_ctrl);

  int list_ctrl_size;
  CRect rect;
  list_ctrl->GetClientRect(rect);
  list_ctrl_size = rect.Width() / 4;
  CString text;

  LVCOLUMN column;
  column.mask = LVCF_TEXT | LVCF_WIDTH;
  column.cx = list_ctrl_size;
  Core()->GetLanguage()->GetString(LNG_SCHEDULE_COLUMNS_SCHEDULE_ALIAS, &text);
  column.pszText = LPWSTR(LPCWSTR(text));
  list_ctrl->InsertColumn(0, &column);
  column.cx = list_ctrl_size;
  Core()->GetLanguage()->GetString(LNG_SCHEDULE_COLUMNS_SCHEDULE_ACTIONS, &text);
  column.pszText = LPWSTR(LPCWSTR(text));
  list_ctrl->InsertColumn(1, &column);
  column.cx = list_ctrl_size;
  Core()->GetLanguage()->GetString(LNG_SCHEDULE_COLUMNS_SCHEDULE_EVENTS, &text);
  column.pszText = LPWSTR(LPCWSTR(text));
  list_ctrl->InsertColumn(2, &column);
  column.cx = rect.Width() - (list_ctrl_size * 3);
  Core()->GetLanguage()->GetString(LNG_SCHEDULE_COLUMNS_LAST_ACTIVATION_TIME, &text);
  column.pszText = LPWSTR(LPCWSTR(text));
  list_ctrl->InsertColumn(3, &column);
}

void SchedulesContainer::SetColumnsWidth(CEListCtrlPointer list_ctrl, int width) {
  int list_ctrl_size = width / 4;
  list_ctrl->SetColumnWidth(0, list_ctrl_size);
  list_ctrl->SetColumnWidth(1, list_ctrl_size);
  list_ctrl->SetColumnWidth(2, list_ctrl_size);
  list_ctrl->SetColumnWidth(3, width - (list_ctrl_size * 3));
}

int Action::GetImage() {
  return ICON_ACTION;
}

BOOL EventSystem::Edit(DWORD) {
  return FALSE;
}
