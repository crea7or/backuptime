// Document modified at : Sunday, May 16, 2010 4:18:10 AM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"

#include "schedule_dialog.h"

#include "add_entries_dialog.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif


DWORD g_controls007[] = {LNG_SCHEDULE_LIST_OF_THE_SCHEDULE_ACTIONS,
                         IDC_07_STATIC_00,
                         LNG_COMMON_OK,
                         IDOK,
                         LNG_COMMON_CANCEL,
                         IDCANCEL,
                         LNG_COMMON_ALIAS,
                         IDC_07_STATIC_02,
                         LNG_COMMON_DESCRIPTION,
                         IDC_07_STATIC_03,
                         LNG_COMMON_ADD,
                         IDC_07_BUTTON_ACTION_ADD,
                         LNG_COMMON_DELETE,
                         IDC_07_BUTTON_ACTION_DELETE,
                         LNG_COMMON_SET_UP,
                         IDC_07_BUTTON_ACTION_SETUP,
                         LNG_COMMON_MOVE_UP,
                         IDC_07_BUTTON_ACTION_MOVE,
                         LNG_COMMON_ADD,
                         IDC_07_BUTTON_TASK_ADD,
                         LNG_COMMON_DELETE,
                         IDC_07_BUTTON_TASK_DELETE,
                         LNG_COMMON_SET_UP,
                         IDC_07_BUTTON_TASK_SETUP,
                         LNG_SCHEDULE_LIST_OF_EVENTS_FOR_A_SCHEDULE_ACTIVATION,
                         IDC_07_STATIC_01,
                         LNG_SCHEDULE_ACTIVE_SCHEDULE,
                         IDC_07_CHECK_ACTIVE,
                         LNG_SCHEDULE_DELETE_SCHEDULE_AFTER_THE_EVENT,
                         IDC_07_CHECK_DELETE_AFTER,
                         0};

DWORD g_tool_tips007[] = {LNG_TOOLTIP_COMMON_HELP_BUTTON,
                          IDC_07_BUTTON_HELP,
                          LNG_TOOLTIP_SCHEDULE_ADD_ACTIONS,
                          IDC_07_BUTTON_ACTION_ADD,
                          LNG_TOOLTIP_SCHEDULE_DELETE_ACTION,
                          IDC_07_BUTTON_ACTION_DELETE,
                          LNG_TOOLTIP_SCHEDULE_SETUP_ACTION,
                          IDC_07_BUTTON_ACTION_SETUP,
                          LNG_TOOLTIP_SCHEDULE_MOVE_ACTION_UP,
                          IDC_07_BUTTON_ACTION_MOVE,
                          LNG_TOOLTIP_SCHEDULE_ADD_EVENT,
                          IDC_07_BUTTON_TASK_ADD,
                          LNG_TOOLTIP_SCHEDULE_DELETE_EVENT,
                          IDC_07_BUTTON_TASK_DELETE,
                          LNG_TOOLTIP_SCHEDULE_SETUP_EVENT,
                          IDC_07_BUTTON_TASK_SETUP,
                          LNG_TOOLTIP_SCHEDULE_SCHEDULE_STATE,
                          IDC_07_CHECK_ACTIVE,
                          LNG_TOOLTIP_SCHEDULE_DELETE_SCHEDULE_AFTER_THE_EVENT_IT_S_USEFUL_FOR,
                          IDC_07_CHECK_DELETE_AFTER,
                          0};

ScheduleDialog::ScheduleDialog(SchedulePointer schedule, CWnd* parent_window /*=NULL*/)
    : CEResizeDialog(ScheduleDialog::IDD, parent_window) {
  SetWindowSettingsStructure(&Core()->GetWindowsSet()->scheduler_editor_);

  tool_tips_ = g_tool_tips007;
  //{{AFX_DATA_INIT( CEScheduleDlg )
  delete_after_event_ = FALSE;
  //}}AFX_DATA_INIT
  schedule_ = schedule;
  alias_ = schedule_->GetAlias();
  old_alias_ = alias_;
  if (alias_.IsEmpty()) {
    Core()->GetLanguage()->GetString(LNG_MESSAGE_NEW_SCHEDULE, &alias_);
  }
  description_ = schedule_->GetDescription();
  active_ = schedule_->IsActive();
  delete_after_event_ = schedule_->IsDeleteAfterEvent();
}

void ScheduleDialog::DoDataExchange(CDataExchange* data_exchange) {
  CEResizeDialog::DoDataExchange(data_exchange);
  //{{AFX_DATA_MAP( CEScheduleDlg )
  DDX_Control(data_exchange, IDC_07_BUTTON_HELP, button_help07_);
  DDX_Control(data_exchange, IDC_07_LIST_TASKS, list_events_);
  DDX_Control(data_exchange, IDC_07_LIST_ACTIONS, list_actions_);
  DDX_Text(data_exchange, IDC_EDIT_ALIAS, alias_);
  DDV_MaxChars(data_exchange, alias_, 32);
  DDX_Text(data_exchange, IDC_EDIT_DESCRIPTION, description_);
  DDV_MaxChars(data_exchange, description_, 256);
  DDX_Check(data_exchange, IDC_07_CHECK_ACTIVE, active_);
  DDX_Check(data_exchange, IDC_07_CHECK_DELETE_AFTER, delete_after_event_);
  //}}AFX_DATA_MAP
}

BEGIN_MESSAGE_MAP(ScheduleDialog, CEResizeDialog)
//{{AFX_MSG_MAP( CEScheduleDlg )
ON_BN_CLICKED(IDC_07_BUTTON_ACTION_ADD, &ScheduleDialog::ActionAdd)
ON_BN_CLICKED(IDC_07_BUTTON_TASK_ADD, &ScheduleDialog::EventAdd)
ON_BN_CLICKED(IDC_07_BUTTON_ACTION_DELETE, &ScheduleDialog::ActionDelete)
ON_BN_CLICKED(IDC_07_BUTTON_ACTION_SETUP, &ScheduleDialog::ActionSetup)
ON_BN_CLICKED(IDC_07_BUTTON_ACTION_MOVE, &ScheduleDialog::ActionMove)
ON_BN_CLICKED(IDC_07_BUTTON_TASK_DELETE, &ScheduleDialog::EventDelete)
ON_NOTIFY(NM_DBLCLK, IDC_07_LIST_ACTIONS, &ScheduleDialog::DblClickListActions)
ON_NOTIFY(NM_DBLCLK, IDC_07_LIST_TASKS, &ScheduleDialog::DblClickListEvents)
ON_BN_CLICKED(IDC_07_BUTTON_TASK_SETUP, &ScheduleDialog::EventSetup)
ON_BN_CLICKED(IDC_07_BUTTON_HELP, &ScheduleDialog::OnButtonHelp)
ON_BN_CLICKED(IDC_07_CHECK_ACTIVE, &ScheduleDialog::OnCheckActive)
ON_NOTIFY(LVN_ITEMCHANGED, IDC_07_LIST_ACTIONS, &ScheduleDialog::OnItemChangedActions)
ON_NOTIFY(LVN_ITEMCHANGED, IDC_07_LIST_TASKS, &ScheduleDialog::OnItemChangedTasks)
ON_NOTIFY(NM_RCLICK, IDC_07_LIST_ACTIONS, &ScheduleDialog::OnRclickListActions)
//}}AFX_MSG_MAP
END_MESSAGE_MAP()

BOOL ScheduleDialog::OnInitDialog() {
  CEResizeDialog::OnInitDialog();

  Core()->GetLanguage()->OnInitWindow(this, g_controls007);

  schedule_->GetEvents()->AddListCtrlColumns(&list_events_, TRUE);
  schedule_->GetEvents()->AddItemsToListCtrl(&list_events_);
  schedule_->GetActions()->AddListCtrlColumns(&list_actions_, TRUE);
  schedule_->GetActions()->AddItemsToListCtrl(&list_actions_);

  ChangeTasksSelection();
  ChangeActionsSelection();

  button_help07_.SetIcon(IDI_ICON_HELP_SMALL);

  return TRUE;
}

void ScheduleDialog::OnOK() {
  if (!UpdateData()) {
    return;
  }
  int index, compare;
  if (!alias_.IsEmpty()) {
    index = Core()->GetSchedules()->SearchBy(alias_);
    compare = alias_.CompareNoCase(old_alias_);
    if (!(index != -1 && compare != 0)) {
      schedule_->SetAlias(alias_);
      schedule_->SetDescription(description_);
      schedule_->SetActive(active_);
      schedule_->SetDeleteAfterEvent(delete_after_event_);
      CEResizeDialog::OnOK();
    } else {
      Core()->GetLanguage()->Warning(BYTE(0x04));
    }
  } else {
    Core()->GetLanguage()->Warning(BYTE(0x03));
  }
}

void ScheduleDialog::OnCancel() {
  CEResizeDialog::OnCancel();
}

void ScheduleDialog::ActionAdd() {
  AddEntriesDialog dialog(Core()->GetActions(), schedule_->GetActions());
  if (dialog.DoModal() == IDOK) {
    schedule_->GetActions()->AddItemsToListCtrl(&list_actions_, TRUE);
    if (dialog.GetAddedAction() != NULL) {
      dialog.GetAddedAction()->Edit();
    }
  }
}

void ScheduleDialog::EventAdd() {
  //  mp_ceSchedule->GetEvents()->AddNew( TYPE_EVENT_TIME, 0, &m_ctrlListEvents );
  AddEntriesDialog dialog(Core()->GetEvents(), schedule_->GetEvents());
  if (dialog.DoModal() == IDOK) {
    schedule_->GetEvents()->AddItemsToListCtrl(&list_events_, TRUE);
    /*
    if ( l_mfcDialog.GetAddedAction() != NULL )
    {
      l_mfcDialog.GetAddedAction()->Edit();
    }
    */
  }
}

void ScheduleDialog::ActionDelete() {
  schedule_->GetActions()->DeleteEntryPlus(&list_actions_);
}

void ScheduleDialog::ActionSetup() {
  schedule_->GetActions()->EditEntry(&list_actions_);
}

void ScheduleDialog::ActionMove() {
  schedule_->GetActions()->MoveUpAction(&list_actions_);
}

void ScheduleDialog::EventDelete() {
  schedule_->GetEvents()->DeleteEntryPlus(&list_events_);
}

void ScheduleDialog::DblClickListActions(NMHDR* /*pNMHDR*/, LRESULT* result) {
  ActionSetup();
  *result = 0;
}

void ScheduleDialog::DblClickListEvents(NMHDR* /*pNMHDR*/, LRESULT* result) {
  EventSetup();
  *result = 0;
}

void ScheduleDialog::EventSetup() {
  schedule_->GetEvents()->EditEntry(&list_events_);
}

void ScheduleDialog::OnButtonHelp() {
  ShellExecute(GetDesktopWindow()->m_hWnd,
               _T( "open" ),
               _T( "HH.EXE" ),
               _T( "ms-its:backuptime.chm::/html/schedule-editor.html" ),
               NULL,
               SW_SHOWDEFAULT);
}

void ScheduleDialog::OnCheckActive() {
  if (UpdateData()) {
    schedule_->SetActive(active_);
  }
}

void ScheduleDialog::OnItemChangedActions(NMHDR* /*pNMHDR*/, LRESULT* result) {
  ChangeActionsSelection();
  *result = 0;
}

void ScheduleDialog::OnItemChangedTasks(NMHDR* /*pNMHDR*/, LRESULT* result) {
  ChangeTasksSelection();
  *result = 0;
}

void ScheduleDialog::ChangeActionsSelection() {
  BOOL enable = FALSE;
  EntryPointer entry = schedule_->GetActions()->GetEntryFromList(&list_actions_);
  if (entry != NULL) {
    enable = TRUE;
  }
  EnableControl(enable, IDC_07_BUTTON_ACTION_DELETE);
  EnableControl(enable, IDC_07_BUTTON_ACTION_SETUP);
  EnableControl(enable, IDC_07_BUTTON_ACTION_MOVE);
}

void ScheduleDialog::ChangeTasksSelection() {
  BOOL enable = FALSE;
  EntryPointer entry = schedule_->GetEvents()->GetEntryFromList(&list_events_);
  if (entry != NULL) {
    enable = TRUE;
  }
  EnableControl(enable, IDC_07_BUTTON_TASK_DELETE);
  EnableControl(enable, IDC_07_BUTTON_TASK_SETUP);
}

void ScheduleDialog::OnRclickListActions(NMHDR* /*pNMHDR*/, LRESULT* result) {
  EntryPointer entry = AbstractContainer::GetEntryFromList(&list_actions_);
  CMenu menu;
  menu.CreatePopupMenu();
  POINT point;
  RECT rect;
  GetCursorPos(&point);
  if (entry != NULL) {
    point.y = 0;
    list_actions_.GetWindowRect(&rect);
    point.y = rect.top;
    list_actions_.GetItemRect(entry->GetListItem(), &rect, LVIR_LABEL);
    point.y += rect.bottom + 1;
  }

  if (Core()->GetLanguage()->GetMenu(LNG_GROUP_ACTION_MENU, &menu)) {
    CString text;
    if (entry == NULL) {
      menu.EnableMenuItem(ID_ACTION_COPY, MF_GRAYED);
      menu.EnableMenuItem(ID_ACTION_EDIT, MF_GRAYED);
      menu.EnableMenuItem(ID_ACTION_MOVE_UP, MF_GRAYED);
      menu.EnableMenuItem(ID_ACTION_DELETE, MF_GRAYED);
    }
    SetForegroundWindow();
    int selected =
        TrackPopupMenuEx(menu.GetSafeHmenu(), TPM_LEFTALIGN | TPM_TOPALIGN | TPM_RETURNCMD, point.x, point.y, GetSafeHwnd(), NULL);
    if (selected) {
      switch (selected) {
        case ID_ACTION_ADD:
          ActionAdd();
          break;
        case ID_ACTION_COPY:
          schedule_->GetActions()->AddNewCopy(entry, &list_actions_);
          break;
        case ID_ACTION_EDIT:
          ActionSetup();
          break;
        case ID_ACTION_MOVE_UP:
          ActionMove();
          break;
        case ID_ACTION_DELETE:
          ActionDelete();
          break;
      }
    }
  }
  /*
  ;
  ;Actions menu
  ;
  F2,01. Add Action
  F2,02. Add copy of Action
  F2,03. Setup Action
  F2,04. %
  F2,05. Move action up
  F2,06. %
  F2,07. Delete Action
  */

  *result = 0;
}

void ScheduleDialog::ReCalculateLayout() {
  int horizontal_offset, vertical_offset;
  GetNewOffset(horizontal_offset, vertical_offset);

  MoveSizeLeft(IDC_07_BUTTON_HELP, horizontal_offset);
  MoveSizeSize(IDC_07_LIST_ACTIONS, horizontal_offset, vertical_offset);
  MoveSizeTopWidth(IDC_07_STATIC_01, vertical_offset, horizontal_offset);
  MoveSizeTopWidth(IDC_07_LIST_TASKS, vertical_offset, horizontal_offset);
  MoveSizeTop(IDC_07_BUTTON_TASK_ADD, vertical_offset);
  MoveSizeTop(IDC_07_BUTTON_TASK_DELETE, vertical_offset);
  MoveSizeTop(IDC_07_BUTTON_TASK_SETUP, vertical_offset);
  MoveSizeTop(IDC_07_CHECK_ACTIVE, vertical_offset);
  MoveSizeTop(IDC_07_CHECK_DELETE_AFTER, vertical_offset);
  MoveSizeTopWidth(IDC_07_STATIC_SEPARATOR1, vertical_offset, horizontal_offset);
  MoveSizeTopWidth(IDC_07_STATIC_SEPARATOR2, vertical_offset, horizontal_offset);

  MoveSizeTop(IDC_07_STATIC_02, vertical_offset);
  MoveSizeTop(IDC_07_STATIC_03, vertical_offset);
  MoveSizeTopWidth(IDC_EDIT_ALIAS, vertical_offset, horizontal_offset);
  MoveSizeTopWidth(IDC_EDIT_DESCRIPTION, vertical_offset, horizontal_offset);
  MoveSizePos(IDOK, horizontal_offset, vertical_offset);
  MoveSizePos(IDCANCEL, horizontal_offset, vertical_offset);

  InvalidateAllControls();
}
