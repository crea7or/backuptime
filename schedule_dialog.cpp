// Document modified at : Sunday, May 16, 2010 4:18:10 AM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"

#include "schedule_dialog.h"

#include "add_entries_dialog.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

#define THIS_WND 0x07

DWORD gControls007[] = {0x0700, IDC_07_STATIC_00,
                        0x0200, IDOK,
                        0x0201, IDCANCEL,
                        0x0202, IDC_07_STATIC_02,
                        0x0203, IDC_07_STATIC_03,
                        0x0204, IDC_07_BUTTON_ACTION_ADD,
                        0x0205, IDC_07_BUTTON_ACTION_DELETE,
                        0x0206, IDC_07_BUTTON_ACTION_SETUP,
                        0x0207, IDC_07_BUTTON_ACTION_MOVE,
                        0x0204, IDC_07_BUTTON_TASK_ADD,
                        0x0205, IDC_07_BUTTON_TASK_DELETE,
                        0x0206, IDC_07_BUTTON_TASK_SETUP,
                        0x0701, IDC_07_STATIC_01,
                        0x0702, IDC_07_CHECK_ACTIVE,
                        0x0703, IDC_07_CHECK_DELETE_AFTER,
                        0};

DWORD gToolTips007[] = {0xA000, IDC_07_BUTTON_HELP,         0xA700, IDC_07_BUTTON_ACTION_ADD,  0xA701, IDC_07_BUTTON_ACTION_DELETE,
                        0xA702, IDC_07_BUTTON_ACTION_SETUP, 0xA703, IDC_07_BUTTON_ACTION_MOVE, 0xA704, IDC_07_BUTTON_TASK_ADD,
                        0xA705, IDC_07_BUTTON_TASK_DELETE,  0xA706, IDC_07_BUTTON_TASK_SETUP,  0xA707, IDC_07_CHECK_ACTIVE,
                        0xA708, IDC_07_CHECK_DELETE_AFTER,  0};

ScheduleDialog::ScheduleDialog(LPSCHEDULE lp_ceSchedule, CWnd* pParent /*=NULL*/) : CEResizeDialog(ScheduleDialog::IDD, pParent) {
  SetWindowSettingsStructure(&Core()->GetWindowsSet()->m_stSchedulerEditor);

  mp_dwordToolTips = gToolTips007;
  //{{AFX_DATA_INIT( CEScheduleDlg )
  m_boolDeleteAfterEvent = FALSE;
  //}}AFX_DATA_INIT
  mp_ceSchedule = lp_ceSchedule;
  m_csAlias = mp_ceSchedule->GetAlias();
  m_csOldAlias = m_csAlias;
  if (m_csAlias.IsEmpty()) {
    Core()->GetLanguage()->GetString(0x00, 0x26, &m_csAlias);
  }
  m_csDescription = mp_ceSchedule->GetDescription();
  m_boolActive = mp_ceSchedule->IsActive();
  m_boolDeleteAfterEvent = mp_ceSchedule->IsDeleteAfterEvent();
}

void ScheduleDialog::DoDataExchange(CDataExchange* pDX) {
  CEResizeDialog::DoDataExchange(pDX);
  //{{AFX_DATA_MAP( CEScheduleDlg )
  DDX_Control(pDX, IDC_07_BUTTON_HELP, m_ctrlButtonHelp07);
  DDX_Control(pDX, IDC_07_LIST_TASKS, m_ctrlListEvents);
  DDX_Control(pDX, IDC_07_LIST_ACTIONS, m_ctrlListActions);
  DDX_Text(pDX, IDC_EDIT_ALIAS, m_csAlias);
  DDV_MaxChars(pDX, m_csAlias, 32);
  DDX_Text(pDX, IDC_EDIT_DESCRIPTION, m_csDescription);
  DDV_MaxChars(pDX, m_csDescription, 256);
  DDX_Check(pDX, IDC_07_CHECK_ACTIVE, m_boolActive);
  DDX_Check(pDX, IDC_07_CHECK_DELETE_AFTER, m_boolDeleteAfterEvent);
  //}}AFX_DATA_MAP
}

BEGIN_MESSAGE_MAP(ScheduleDialog, CEResizeDialog)
//{{AFX_MSG_MAP( CEScheduleDlg )
ON_BN_CLICKED(IDC_07_BUTTON_ACTION_ADD, ActionAdd)
ON_BN_CLICKED(IDC_07_BUTTON_TASK_ADD, EventAdd)
ON_BN_CLICKED(IDC_07_BUTTON_ACTION_DELETE, ActionDelete)
ON_BN_CLICKED(IDC_07_BUTTON_ACTION_SETUP, ActionSetup)
ON_BN_CLICKED(IDC_07_BUTTON_ACTION_MOVE, ActionMove)
ON_BN_CLICKED(IDC_07_BUTTON_TASK_DELETE, EventDelete)
ON_NOTIFY(NM_DBLCLK, IDC_07_LIST_ACTIONS, DblClickListActions)
ON_NOTIFY(NM_DBLCLK, IDC_07_LIST_TASKS, DblClickListEvents)
ON_BN_CLICKED(IDC_07_BUTTON_TASK_SETUP, EventSetup)
ON_BN_CLICKED(IDC_07_BUTTON_HELP, OnButtonHelp)
ON_BN_CLICKED(IDC_07_CHECK_ACTIVE, OnCheckActive)
ON_NOTIFY(LVN_ITEMCHANGED, IDC_07_LIST_ACTIONS, OnItemChangedActions)
ON_NOTIFY(LVN_ITEMCHANGED, IDC_07_LIST_TASKS, OnItemChangedTasks)
ON_NOTIFY(NM_RCLICK, IDC_07_LIST_ACTIONS, OnRclickListActions)
//}}AFX_MSG_MAP
END_MESSAGE_MAP()

BOOL ScheduleDialog::OnInitDialog() {
  CEResizeDialog::OnInitDialog();

  Core()->GetLanguage()->OnInitWindow(this, gControls007);

  mp_ceSchedule->GetEvents()->AddListCtrlColumns(&m_ctrlListEvents, TRUE);
  mp_ceSchedule->GetEvents()->AddItemsToListCtrl(&m_ctrlListEvents);
  mp_ceSchedule->GetActions()->AddListCtrlColumns(&m_ctrlListActions, TRUE);
  mp_ceSchedule->GetActions()->AddItemsToListCtrl(&m_ctrlListActions);

  ChangeTasksSelection();
  ChangeActionsSelection();

  m_ctrlButtonHelp07.SetIcon(IDI_ICON_HELP_SMALL);

  return TRUE;
}

void ScheduleDialog::OnOK() {
  if (!UpdateData()) {
    return;
  }
  int l_intIndex, l_intCompare;
  if (!m_csAlias.IsEmpty()) {
    l_intIndex = Core()->GetSchedules()->SearchBy(m_csAlias);
    l_intCompare = m_csAlias.CompareNoCase(m_csOldAlias);
    if (!(l_intIndex != -1 && l_intCompare != 0)) {
      mp_ceSchedule->SetAlias(m_csAlias);
      mp_ceSchedule->SetDescription(m_csDescription);
      mp_ceSchedule->SetActive(m_boolActive);
      mp_ceSchedule->SetDeleteAfterEvent(m_boolDeleteAfterEvent);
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
  AddEntriesDialog l_mfcDialog(Core()->GetActions(), mp_ceSchedule->GetActions());
  if (l_mfcDialog.DoModal() == IDOK) {
    mp_ceSchedule->GetActions()->AddItemsToListCtrl(&m_ctrlListActions, TRUE);
    if (l_mfcDialog.GetAddedAction() != NULL) {
      l_mfcDialog.GetAddedAction()->Edit();
    }
  }
}

void ScheduleDialog::EventAdd() {
  //  mp_ceSchedule->GetEvents()->AddNew( TYPE_EVENT_TIME, 0, &m_ctrlListEvents );
  AddEntriesDialog l_mfcDialog(Core()->GetEvents(), mp_ceSchedule->GetEvents());
  if (l_mfcDialog.DoModal() == IDOK) {
    mp_ceSchedule->GetEvents()->AddItemsToListCtrl(&m_ctrlListEvents, TRUE);
    /*
    if ( l_mfcDialog.GetAddedAction() != NULL )
    {
      l_mfcDialog.GetAddedAction()->Edit();
    }
    */
  }
}

void ScheduleDialog::ActionDelete() {
  mp_ceSchedule->GetActions()->DeleteEntryPlus(&m_ctrlListActions);
}

void ScheduleDialog::ActionSetup() {
  mp_ceSchedule->GetActions()->EditEntry(&m_ctrlListActions);
}

void ScheduleDialog::ActionMove() {
  mp_ceSchedule->GetActions()->MoveUpAction(&m_ctrlListActions);
}

void ScheduleDialog::EventDelete() {
  mp_ceSchedule->GetEvents()->DeleteEntryPlus(&m_ctrlListEvents);
}

void ScheduleDialog::DblClickListActions(NMHDR* /*pNMHDR*/, LRESULT* pResult) {
  ActionSetup();
  *pResult = 0;
}

void ScheduleDialog::DblClickListEvents(NMHDR* /*pNMHDR*/, LRESULT* pResult) {
  EventSetup();
  *pResult = 0;
}

void ScheduleDialog::EventSetup() {
  mp_ceSchedule->GetEvents()->EditEntry(&m_ctrlListEvents);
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
    mp_ceSchedule->SetActive(m_boolActive);
  }
}

void ScheduleDialog::OnItemChangedActions(NMHDR* /*pNMHDR*/, LRESULT* pResult) {
  ChangeActionsSelection();
  *pResult = 0;
}

void ScheduleDialog::OnItemChangedTasks(NMHDR* /*pNMHDR*/, LRESULT* pResult) {
  ChangeTasksSelection();
  *pResult = 0;
}

void ScheduleDialog::ChangeActionsSelection() {
  BOOL l_boolEnable = FALSE;
  LPENTRY entryPtr = mp_ceSchedule->GetActions()->GetEntryFromList(&m_ctrlListActions);
  if (entryPtr != NULL) {
    l_boolEnable = TRUE;
  }
  EnableControl(l_boolEnable, IDC_07_BUTTON_ACTION_DELETE);
  EnableControl(l_boolEnable, IDC_07_BUTTON_ACTION_SETUP);
  EnableControl(l_boolEnable, IDC_07_BUTTON_ACTION_MOVE);
}

void ScheduleDialog::ChangeTasksSelection() {
  BOOL l_boolEnable = FALSE;
  LPENTRY entryPtr = mp_ceSchedule->GetEvents()->GetEntryFromList(&m_ctrlListEvents);
  if (entryPtr != NULL) {
    l_boolEnable = TRUE;
  }
  EnableControl(l_boolEnable, IDC_07_BUTTON_TASK_DELETE);
  EnableControl(l_boolEnable, IDC_07_BUTTON_TASK_SETUP);
}

void ScheduleDialog::OnRclickListActions(NMHDR* /*pNMHDR*/, LRESULT* pResult) {
  LPENTRY entryPtr = AbstractContainer::GetEntryFromList(&m_ctrlListActions);
  CMenu l_mfcMenu;
  l_mfcMenu.CreatePopupMenu();
  POINT l_stPoint;
  RECT l_stRect;
  GetCursorPos(&l_stPoint);
  if (entryPtr != NULL) {
    l_stPoint.y = 0;
    m_ctrlListActions.GetWindowRect(&l_stRect);
    l_stPoint.y = l_stRect.top;
    m_ctrlListActions.GetItemRect(entryPtr->GetListItem(), &l_stRect, LVIR_LABEL);
    l_stPoint.y += l_stRect.bottom + 1;
  }

  if (Core()->GetLanguage()->GetMenu(0xF2, &l_mfcMenu)) {
    CString l_csText;
    if (entryPtr == NULL) {
      l_mfcMenu.EnableMenuItem(ID_ACTION_COPY, MF_GRAYED);
      l_mfcMenu.EnableMenuItem(ID_ACTION_EDIT, MF_GRAYED);
      l_mfcMenu.EnableMenuItem(ID_ACTION_MOVE_UP, MF_GRAYED);
      l_mfcMenu.EnableMenuItem(ID_ACTION_DELETE, MF_GRAYED);
    }
    SetForegroundWindow();
    int l_intSelected = TrackPopupMenuEx(
        l_mfcMenu.GetSafeHmenu(), TPM_LEFTALIGN | TPM_TOPALIGN | TPM_RETURNCMD, l_stPoint.x, l_stPoint.y, GetSafeHwnd(), NULL);
    if (l_intSelected) {
      switch (l_intSelected) {
        case ID_ACTION_ADD:
          ActionAdd();
          break;
        case ID_ACTION_COPY:
          mp_ceSchedule->GetActions()->AddNewCopy(entryPtr, &m_ctrlListActions);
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

  *pResult = 0;
}

void ScheduleDialog::ReCalculateLayout() {
  int l_intDx, l_intDy;
  GetNewOffset(l_intDx, l_intDy);

  MoveSizeLeft(IDC_07_BUTTON_HELP, l_intDx);
  MoveSizeSize(IDC_07_LIST_ACTIONS, l_intDx, l_intDy);
  MoveSizeTopWidth(IDC_07_STATIC_01, l_intDy, l_intDx);
  MoveSizeTopWidth(IDC_07_LIST_TASKS, l_intDy, l_intDx);
  MoveSizeTop(IDC_07_BUTTON_TASK_ADD, l_intDy);
  MoveSizeTop(IDC_07_BUTTON_TASK_DELETE, l_intDy);
  MoveSizeTop(IDC_07_BUTTON_TASK_SETUP, l_intDy);
  MoveSizeTop(IDC_07_CHECK_ACTIVE, l_intDy);
  MoveSizeTop(IDC_07_CHECK_DELETE_AFTER, l_intDy);
  MoveSizeTopWidth(IDC_07_STATIC_SEPARATOR1, l_intDy, l_intDx);
  MoveSizeTopWidth(IDC_07_STATIC_SEPARATOR2, l_intDy, l_intDx);

  MoveSizeTop(IDC_07_STATIC_02, l_intDy);
  MoveSizeTop(IDC_07_STATIC_03, l_intDy);
  MoveSizeTopWidth(IDC_EDIT_ALIAS, l_intDy, l_intDx);
  MoveSizeTopWidth(IDC_EDIT_DESCRIPTION, l_intDy, l_intDx);
  MoveSizePos(IDOK, l_intDx, l_intDy);
  MoveSizePos(IDCANCEL, l_intDx, l_intDy);

  InvalidateAllControls();
}
