// Document modified at : Thursday, April 20, 2017 3:42:15 AM , by user : Pavel , from computer : CREA7OR
// BackUpDlg.cpp : implementation file
#include "stdafx.h"

#include "BackUpDlg.h"

#include <Dbt.h>
#include <setupapi.h>

#include "CESettingsDlg.h"
#include "entry.h"
#include "event.h"
#include "ui/native_reporting.h"

static const GUID GUID_DEVINTERFACE_LIST[] = {
    // GUID_DEVINTERFACE_USB_DEVICE
    {0xA5DCBF10, 0x6530, 0x11D2, {0x90, 0x1F, 0x00, 0xC0, 0x4F, 0xB9, 0x51, 0xED}},

    // GUID_DEVINTERFACE_DISK
    {0x53f56307, 0xb6bf, 0x11d0, {0x94, 0xf2, 0x00, 0xa0, 0xc9, 0x1e, 0xfb, 0x8b}},

    // GUID_DEVINTERFACE_HID,
    //{ 0x4D1E55B2, 0xF16F, 0x11CF, { 0x88, 0xCB, 0x00, 0x11, 0x11, 0x00, 0x00, 0x30 } },

    // GUID_NDIS_LAN_CLASS
    //{ 0xad498944, 0x762f, 0x11d0, { 0x8d, 0xcb, 0x00, 0xc0, 0x4f, 0xc3, 0x35, 0x8c } }

    //// GUID_DEVINTERFACE_COMPORT
    //{ 0x86e0d1e0, 0x8089, 0x11d0, { 0x9c, 0xe4, 0x08, 0x00, 0x3e, 0x30, 0x1f, 0x73 } },

    //// GUID_DEVINTERFACE_SERENUM_BUS_ENUMERATOR
    //{ 0x4D36E978, 0xE325, 0x11CE, { 0xBF, 0xC1, 0x08, 0x00, 0x2B, 0xE1, 0x03, 0x18 } },

    //// GUID_DEVINTERFACE_PARALLEL
    //{ 0x97F76EF0, 0xF883, 0x11D0, { 0xAF, 0x1F, 0x00, 0x00, 0xF8, 0x00, 0x84, 0x5C } },

    //// GUID_DEVINTERFACE_PARCLASS
    //{ 0x811FC6A5, 0xF728, 0x11D0, { 0xA5, 0x37, 0x00, 0x00, 0xF8, 0x75, 0x3E, 0xD1 } }
};

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif


DWORD g_controls003[] = {LNG_MAIN_NEW, IDC_03_BUTTON_NEW, LNG_MAIN_RUN, IDC_03_BUTTON_RUNNOW, LNG_MAIN_SETTINGS, IDC_03_BUTTON_SETTING, 0};

DWORD g_tool_tips003[] = {LNG_TOOLTIP_MAIN_CREATE_A_NEW_SCHEDULE,
                          IDC_03_BUTTON_NEW,
                          LNG_TOOLTIP_MAIN_EDIT_VIEW_SCHEDULE,
                          IDC_03_BUTTON_EDIT,
                          LNG_TOOLTIP_MAIN_DELETE_SCHEDULE,
                          IDC_03_BUTTON_DELETE,
                          LNG_TOOLTIP_MAIN_START_SCHEDULE_ACTIONS,
                          IDC_03_BUTTON_RUNNOW,
                          LNG_TOOLTIP_MAIN_BACKUPTIME_SETTINGS,
                          IDC_03_BUTTON_SETTING,
                          LNG_TOOLTIP_MAIN_BACKUPTIME_HELP,
                          IDC_03_BUTTON_HELP,
                          LNG_TOOLTIP_MAIN_INFORMATION_ABOUT_BACKUPTIME,
                          IDC_03_BUTTON_ABOUT,
                          LNG_TOOLTIP_MAIN_STATUS_BAR,
                          IDC_03_STATIC_STATUS,
                          0};

#include "CEUpdaterDlg.h"

CBackUpDlg::CBackUpDlg(CWnd* parent_window /*=NULL*/) : CEResizeDialog(CBackUpDlg::IDD, parent_window) {
  main_window_ = TRUE;
  SetWindowSettingsStructure(&Core()->GetWindowsSet()->main_window_);
  //{{AFX_DATA_INIT( CBackUpDlg )
  //}}AFX_DATA_INIT
  allow_timer_ = TRUE;
  tool_tips_ = g_tool_tips003;
  selected_list_ = 0;
  access_messages_ = FALSE;
  updater_service_.CheckForUpdates();
}

CBackUpDlg::~CBackUpDlg() {
  if (service_view_)
    service_view_->Stop();
}

backup::client::Exchange CBackUpDlg::ServiceExchange() {
  return backup::client::NativeExchange();
}

BOOL CBackUpDlg::OnCommand(WPARAM wParam, LPARAM lParam) {
  if (service_view_) {
    const auto id = LOWORD(wParam), code = HIWORD(wParam);
    if (id == IDC_SERVICE_OWNER_FILTER && code == CBN_SELCHANGE) {
      service_view_->FilterChanged();
      return TRUE;
    }
    if (code == BN_CLICKED) {
      if (id == IDC_SERVICE_RETRY_REQUEST) {
        service_view_->Retry();
        return TRUE;
      }
      if (id == IDC_SERVICE_RESUME_DRAFT) {
        service_view_->Resume();
        return TRUE;
      }
      if (id == IDC_SERVICE_DISCARD_DRAFT) {
        service_view_->Discard();
        return TRUE;
      }
    }
  }
  return CEResizeDialog::OnCommand(wParam, lParam);
}

void CBackUpDlg::DoDataExchange(CDataExchange* data_exchange) {
  CEResizeDialog::DoDataExchange(data_exchange);
  //{{AFX_DATA_MAP( CBackUpDlg )
  DDX_Control(data_exchange, IDC_03_BUTTON_SETTING, button_settings_);
  DDX_Control(data_exchange, IDC_03_BUTTON_RUNNOW, button_run_);
  DDX_Control(data_exchange, IDC_03_BUTTON_HELP, help_button_);
  DDX_Control(data_exchange, IDC_03_BUTTON_NEW, button_new_);
  DDX_Control(data_exchange, IDC_03_BUTTON_EDIT, button_edit_);
  DDX_Control(data_exchange, IDC_03_BUTTON_DELETE, button_delete_);
  DDX_Control(data_exchange, IDC_03_BUTTON_ABOUT, button_about_);
  DDX_Control(data_exchange, IDC_03_LIST_SCHEDULES, schedules_list_);
  DDX_Control(data_exchange, IDC_03_LIST_ACTIONS, actions_list_);
  DDX_Control(data_exchange, IDC_03_LIST_LOG, messages_list_);
  DDX_Control(data_exchange, IDC_03_TAB_MAIN, tab_ctrl_);
  //}}AFX_DATA_MAP
}

BEGIN_MESSAGE_MAP(CBackUpDlg, CEResizeDialog)
//{{AFX_MSG_MAP( CBackUpDlg )
//	ON_WM_ERASEBKGND()
ON_WM_PAINT()
ON_BN_CLICKED(IDC_03_BUTTON_NEW, &CBackUpDlg::OnButtonNew)
ON_BN_CLICKED(IDC_03_BUTTON_ABOUT, &CBackUpDlg::OnButtonAbout)
ON_NOTIFY(TCN_SELCHANGE, IDC_03_TAB_MAIN, &CBackUpDlg::OnSelectChangeTab)
ON_BN_CLICKED(IDC_03_BUTTON_EDIT, &CBackUpDlg::OnButtonEdit)
ON_WM_TIMER()
ON_NOTIFY(NM_DBLCLK, IDC_03_LIST_SCHEDULES, &CBackUpDlg::OnDblClickList)
ON_NOTIFY(LVN_ITEMCHANGED, IDC_03_LIST_SCHEDULES, &CBackUpDlg::OnChangedListItem)
ON_NOTIFY(NM_RCLICK, IDC_03_LIST_SCHEDULES, &CBackUpDlg::OnRclickList)
ON_NOTIFY(NM_DBLCLK, IDC_03_LIST_ACTIONS, &CBackUpDlg::OnDblClickList)
ON_NOTIFY(LVN_ITEMCHANGED, IDC_03_LIST_ACTIONS, &CBackUpDlg::OnChangedListItem)
ON_NOTIFY(NM_RCLICK, IDC_03_LIST_ACTIONS, &CBackUpDlg::OnRclickList)
ON_NOTIFY(NM_DBLCLK, IDC_03_LIST_LOG, &CBackUpDlg::OnDblClickList)
ON_NOTIFY(LVN_ITEMCHANGED, IDC_03_LIST_LOG, &CBackUpDlg::OnChangedListItem)
ON_NOTIFY(NM_RCLICK, IDC_03_LIST_LOG, &CBackUpDlg::OnRclickList)
ON_BN_CLICKED(IDC_03_BUTTON_DELETE, &CBackUpDlg::OnButtonDelete)
ON_BN_CLICKED(IDC_03_BUTTON_RUNNOW, &CBackUpDlg::OnButtonRunnow)
ON_BN_CLICKED(IDC_03_BUTTON_SETTING, &CBackUpDlg::OnButtonSetting)
ON_BN_CLICKED(IDC_03_BUTTON_HELP, &CBackUpDlg::OnButtonHelp)
ON_MESSAGE(WM_DEVICECHANGE, &CBackUpDlg::OnDeviceChange)
ON_WM_QUERYENDSESSION()
//}}AFX_MSG_MAP
END_MESSAGE_MAP()

BOOL CBackUpDlg::OnInitDialog() {
  CEResizeDialog::OnInitDialog();
  if (!Core()->ClientOnly())
    device_events_.Prime(GetLogicalDrives());

  button_settings_.SetIcon(IDI_TOOLBAR_SETTINGS);
  button_run_.SetIcon(IDI_TOOLBAR_RUN);
  help_button_.SetIcon(IDI_TOOLBAR_HELP);
  button_new_.SetIcon(IDI_TOOLBAR_NEW);
  button_edit_.SetIcon(IDI_TOOLBAR_EDIT);
  button_delete_.SetIcon(IDI_TOOLBAR_DELETE);
  button_about_.SetIcon(IDI_TOOLBAR_ABOUT);
  tab_ctrl_.SetImageList(Core()->GetImages()->GetSmallImagesList());

  CString text;
  TCITEM tc_item;
  tc_item.mask = TCIF_TEXT | TCIF_IMAGE;
  Core()->GetLanguage()->GetString(LNG_MAIN_SCHEDULES, &text);
  tc_item.pszText = LPWSTR(LPCWSTR(text));
  tc_item.iImage = ICON_SCHEDULES;
  tab_ctrl_.InsertItem(0, &tc_item);
  Core()->GetLanguage()->GetString(LNG_MAIN_ACTIONS, &text);
  tc_item.pszText = LPWSTR(LPCWSTR(text));
  tc_item.iImage = ICON_ACTIONS;
  tab_ctrl_.InsertItem(1, &tc_item);
  Core()->GetLanguage()->GetString(LNG_MAIN_LOG, &text);
  tc_item.pszText = LPWSTR(LPCWSTR(text));
  tc_item.iImage = ICON_MESSAGES;
  tab_ctrl_.InsertItem(2, &tc_item);

  if (Core()->ClientOnly()) {
    service_view_ = std::make_unique<backup::ui::ServiceView>(*this, ServiceExchange());
    service_view_->Initialize();
    ChangeTab(0);
    timer_ = SetTimer(IDT_MAIN_REFRESH, 250, nullptr);
    Core()->GetLanguage()->OnInitWindow(this, g_controls003);
    tray_icon_type_ = FALSE;
    if (Core()->GetInterfaceSet()->system_tray_icon_)
      UpdateTray(NIM_ADD, Core()->GetImages()->GetIconTray(FALSE), BACKUPTIME);
    if (Core()->GetInterfaceSet()->run_minimized_)
      MinimizeAppWindow();
    else
      ShowAppWindow();
    return TRUE;
  }
  Core()->GetSchedules()->AddListCtrlColumns(&schedules_list_, FALSE);
  Core()->GetSchedules()->AddItemsToListCtrl(&schedules_list_);
  Core()->GetActions()->AddListCtrlColumns(&actions_list_, FALSE);
  Core()->GetActions()->AddItemsToListCtrl(&actions_list_);
  Core()->GetMessages()->AddListCtrlColumns(&messages_list_, FALSE);
  Core()->GetMessages()->AddItemsToListCtrl(&messages_list_);

  ChangeTab(0);

  timer_ = SetTimer(IDT_MAIN_REFRESH, 900, NULL);

  Core()->GetLanguage()->PrintActiveLanguage();
  Core()->GetLanguage()->GetString(LNG_MESSAGE_BACKUPTIME_STARTED, &text);  // startup
  Core()->GetMessages()->AddMessage(text);

  if (!Core()->GetRunTimeSet()->shutdown_privilege_available_) {
    Core()->GetLanguage()->GetString(LNG_MESSAGE_ACTION_POWER_SUPPLY_IS_DISABLED, &text);  // startup
    Core()->GetMessages()->AddMessage(text, MICON_ERROR);
  }

  if (Core()->GetInterfaceSet()->system_tray_icon_) {
    tray_icon_type_ = FALSE;
    UpdateTray(NIM_ADD, Core()->GetImages()->GetIconTray(tray_icon_type_), BACKUPTIME);
  }

  if (Core()->GetInterfaceSet()->run_minimized_) {
    MinimizeAppWindow();
  } else {
    ShowAppWindow();
  }

  Core()->GetLanguage()->OnInitWindow(this, g_controls003);

  access_messages_ = TRUE;

  // register for device change notifications
  HDEVNOTIFY h_dev_notify;
  DEV_BROADCAST_DEVICEINTERFACE notification_filter;
  ZeroMemory(&notification_filter, sizeof(notification_filter));
  notification_filter.dbcc_size = sizeof(DEV_BROADCAST_DEVICEINTERFACE);
  notification_filter.dbcc_devicetype = DBT_DEVTYP_DEVICEINTERFACE;
  for (int i = 0; i < sizeof(GUID_DEVINTERFACE_LIST) / sizeof(GUID); i++) {
    notification_filter.dbcc_classguid = GUID_DEVINTERFACE_LIST[i];
    h_dev_notify = RegisterDeviceNotification(this->GetSafeHwnd(), &notification_filter, DEVICE_NOTIFY_WINDOW_HANDLE);
    if (!h_dev_notify) {
      // AfxMessageBox( CString( "Can't register device notification " ), MB_ICONEXCLAMATION );
      // return FALSE;
    }
  }

  return TRUE;
}

void CBackUpDlg::OnSelectChangeTab(NMHDR* notification, LRESULT* result) {
  int selected = TabCtrl_GetCurSel(notification->hwndFrom);
  ChangeTab(selected);
  *result = 0;
}

void CBackUpDlg::ChangeTab(const int selected) {
  switch (selected) {
    case 0:
      EnableControl(TRUE, IDC_03_BUTTON_NEW);
      actions_list_.ShowWindow(SW_HIDE);
      messages_list_.ShowWindow(SW_HIDE);
      schedules_list_.ShowWindow(SW_SHOW);
      selected_list_ = 0;
      break;
    case 1:
      EnableControl(FALSE, IDC_03_BUTTON_NEW);
      messages_list_.ShowWindow(SW_HIDE);
      schedules_list_.ShowWindow(SW_HIDE);
      actions_list_.ShowWindow(SW_SHOW);
      selected_list_ = 1;
      break;
    case 2:
      EnableControl(FALSE, IDC_03_BUTTON_NEW);
      schedules_list_.ShowWindow(SW_HIDE);
      actions_list_.ShowWindow(SW_HIDE);
      messages_list_.ShowWindow(SW_SHOW);
      selected_list_ = 2;
      int count = messages_list_.GetItemCount();
      if (count > 0) {
        messages_list_.EnsureVisible(count - 1, FALSE);
      }
      break;
  };

  ChangeListSelection();
  GetCurrentListCtrl()->CheckColumnsWidth();
  GetCurrentListCtrl()->Invalidate();    // to guarantee repaint
  GetCurrentListCtrl()->UpdateWindow();  // repaint now ( optional )
}

CEListCtrl* CBackUpDlg::GetCurrentListCtrl() {
  CEListCtrl* current_list;

  if (selected_list_ == 0) {
    current_list = &schedules_list_;
  } else if (selected_list_ == 1) {
    current_list = &actions_list_;
  } else {
    current_list = &messages_list_;
  }

  return current_list;
}

void CBackUpDlg::TrayRightClick() {
  switch (Core()->GetLanguage()->ShowMenu(LNG_GROUP_TRAY_MENU, this)) {
    case ID_TRAY_ABOUT:
      ShowAboutBox();
      break;
    case ID_TRAY_SHOW_WINDOW:
      ShowAppWindow();
      break;
    case ID_TRAY_RESET_POSITION:
      WndResetPosition();
      break;
    case ID_TRAY_EXIT:
      OnCancel();
      break;
  }
}

void CBackUpDlg::ChangeListSelection() {
  if (service_view_) {
    service_view_->Selection();
    return;
  }
  if (AbstractContainer::IsSelectedReadOnly(GetCurrentListCtrl())) {
    EnableControl(FALSE, IDC_03_BUTTON_EDIT);
    EnableControl(FALSE, IDC_03_BUTTON_DELETE);
  } else {
    EnableControl(TRUE, IDC_03_BUTTON_EDIT);
    EnableControl(TRUE, IDC_03_BUTTON_DELETE);
  }
  EnableControl(Core()->GetSchedules()->IsActive(GetCurrentListCtrl()), IDC_03_BUTTON_RUNNOW);
}

void CBackUpDlg::OnButtonNew() {
  if (service_view_) {
    service_view_->New();
    return;
  }
  if (tab_ctrl_.GetCurSel() == 0) {
    Core()->GetSchedules()->AddNew(TYPE_SCHEDULE, 0, GetCurrentListCtrl());
    SaveApplicationSettings();
  };
}

void CBackUpDlg::OnButtonAbout() {
  ShowAboutBox();
}

void CBackUpDlg::OnButtonEdit() {
  if (service_view_) {
    service_view_->Edit();
    return;
  }
  switch (tab_ctrl_.GetCurSel()) {
    case 0:
      Core()->GetSchedules()->EditEntry(GetCurrentListCtrl());
      SaveApplicationSettings();
      break;
    case 2:
      Core()->GetMessages()->EditEntry(GetCurrentListCtrl());
      break;
  };
}

void CBackUpDlg::OnButtonDelete() {
  if (service_view_) {
    service_view_->Remove();
    return;
  }
  if (tab_ctrl_.GetCurSel() == 0) {
    Core()->GetSchedules()->DeleteEntryPlus(GetCurrentListCtrl());
    SaveApplicationSettings();
  };
}

void CBackUpDlg::OnDblClickList(NMHDR* /*pNMHDR*/, LRESULT* result) {
  OnButtonEdit();
  *result = 0;
}

void CBackUpDlg::OnPaint() {
  if (IsIconic()) {
    CPaintDC dc(this);  // device context for painting
    SendMessage(WM_ICONERASEBKGND, (WPARAM)dc.GetSafeHdc(), 0);
    // Center icon in client rectangle
    int cx_icon = GetSystemMetrics(SM_CXICON);
    int cy_icon = GetSystemMetrics(SM_CYICON);
    CRect rect;
    GetClientRect(&rect);
    int x = (rect.Width() - cx_icon + 1) / 2;
    int y = (rect.Height() - cy_icon + 1) / 2;
    // Draw the icon
    dc.DrawIcon(x, y, Core()->GetMainIcon());
  } else {
    CDialog::OnPaint();
  }
}

void CBackUpDlg::ReCalculateLayout() {
  CRect rect_ctrl;
  int horizontal_offset, vertical_offset;
  GetNewOffset(horizontal_offset, vertical_offset);
  MoveSizeSize(IDC_03_TAB_MAIN, horizontal_offset, vertical_offset);
  MoveSizeSize(IDC_03_LIST_SCHEDULES, horizontal_offset, vertical_offset);
  MoveSizeSize(IDC_03_LIST_ACTIONS, horizontal_offset, vertical_offset);
  MoveSizeSize(IDC_03_LIST_LOG, horizontal_offset, vertical_offset);
  MoveSizeTopWidth(IDC_03_STATIC_STATUS, vertical_offset, horizontal_offset);
  MoveSizeLeft(IDC_03_STATIC_SEPARATOR, horizontal_offset);
  MoveSizeLeft(IDC_03_BUTTON_HELP, horizontal_offset);
  MoveSizeLeft(IDC_03_BUTTON_ABOUT, horizontal_offset);
  MoveSizeWidth(IDC_03_STATIC_TOOLBAR, horizontal_offset);
  MoveSizeWidth(IDC_03_STATIC_TOOLBAR2, horizontal_offset);
  InvalidateAllControls();
}

void CBackUpDlg::OnTimer(UINT_PTR timer_id) {
  if (service_view_) {
    if (!allow_timer_)
      return;
    allow_timer_ = FALSE;

    struct RestoreClientTimer {
      BOOL& allowed;

      ~RestoreClientTimer() {
        allowed = TRUE;
      }
    } restore{allow_timer_};

    service_view_->Tick();
    PollUpdater();
    CEResizeDialog::OnTimer(timer_id);
    return;
  }
  backup::ui::DrainNativeReports(Core());
  if (allow_timer_) {
    allow_timer_ = FALSE;

    struct RestoreTimer {
      BOOL& allowed;

      ~RestoreTimer() {
        allowed = TRUE;
      }
    } restore_timer{allow_timer_};

    const EventData data = ReadTimerEvent();
    DispatchEvent(data);

    // Core()->GetSchedules()->Check( &l_mfcTimeCheck );
    Core()->GetJobs()->FreeMemory();
    PollUpdater();

    CString temporary_text, message;
    Core()->GetLanguage()->GetString(LNG_MESSAGE_MONITORED_SCHEDULES_ACTIVE_SCHEDULES, &temporary_text);  // Status bar info
    message.Format(temporary_text, Core()->GetSchedules()->GetEntriesCount(), JobCount());
    message = _T( " " ) + message;
    SetDlgItemText(IDC_03_STATIC_STATUS, message);

    if (Core()->GetInterfaceSet()->system_tray_icon_) {
      HWND wnd_tray = ShellTrayWindow();
      if (Core()->GetRunTimeSet()->system_tray_wnd_ != wnd_tray) {
        tray_icon_type_ = FALSE;
        system_tray_icon_ = FALSE;
        UpdateTray(NIM_ADD, Core()->GetImages()->GetIconTray(tray_icon_type_), BACKUPTIME);
        Core()->GetRunTimeSet()->system_tray_wnd_ = wnd_tray;
      }
      if (JobCount() > 0) {
        if (!tray_icon_type_) {
          tray_icon_type_ = TRUE;
          UpdateTray(NIM_MODIFY, Core()->GetImages()->GetIconTray(tray_icon_type_), BACKUPTIME);
        }
      } else {
        if (tray_icon_type_) {
          tray_icon_type_ = FALSE;
          UpdateTray(NIM_MODIFY, Core()->GetImages()->GetIconTray(tray_icon_type_), BACKUPTIME);
        }
      }
    }
    allow_timer_ = TRUE;
  }

  if (access_messages_) {
    std::lock_guard<std::recursive_mutex> lock(*Core()->GetMessages()->GetCriticalSection());
    if (Core()->GetMessages()->IsUpdated()) {
      Core()->GetMessages()->CleanUp(&messages_list_);
      Core()->GetMessages()->AutoAdd(&messages_list_);
    }
  }

  CEResizeDialog::OnTimer(timer_id);
}

void CBackUpDlg::OnChangedListItem(NMHDR* /*pNMHDR*/, LRESULT* result) {
  ChangeListSelection();
  *result = 0;
}

void CBackUpDlg::OnButtonRunnow() {
  if (service_view_) {
    service_view_->Run();
    return;
  }
  SchedulePointer schedule = dynamic_cast<SchedulePointer>(AbstractContainer::GetEntryFromList(GetCurrentListCtrl()));
  if (schedule != NULL) {
    CString text, message;
    Core()->GetLanguage()->GetString(LNG_MESSAGE_SCHEDULE_MANUAL_ACTIVATION, &text);
    message.Format(text, schedule->GetAlias());
    Core()->GetMessages()->AddMessage(message, MICON_WARNING);
    schedule->StartActions();
    SaveApplicationSettings();
  }
}

void CBackUpDlg::OnButtonSetting() {
  CESettingsDlg settings_dlg;
  BOOL tray = Core()->GetInterfaceSet()->system_tray_icon_;
  if (settings_dlg.DoModal() == IDOK) {
    if (tray != Core()->GetInterfaceSet()->system_tray_icon_) {
      if (Core()->GetInterfaceSet()->system_tray_icon_) {
        tray_icon_type_ = FALSE;
        UpdateTray(NIM_ADD, Core()->GetImages()->GetIconTray(tray_icon_type_), BACKUPTIME);
      } else {
        UpdateTray(NIM_DELETE, Core()->GetImages()->GetIconTray(tray_icon_type_), BACKUPTIME);
      }
    }
    SaveApplicationSettings();
  }
}

void CBackUpDlg::OnButtonHelp() {
  OpenHelpPage(L"ms-its:backuptime.chm::/html/main-window.html");
}

BOOL CBackUpDlg::SaveApplicationSettings() {
  return Core()->SaveSettings();
}

EventData CBackUpDlg::ReadTimerEvent() {
  EventData data;
  data.type = TYPE_EVENT_TIME;
  return data;
}

void CBackUpDlg::PollUpdater() {
  updater_service_.Poll(this);
}

void CBackUpDlg::StopUpdater() {
  updater_service_.Shutdown();
}

int CBackUpDlg::JobCount() {
  if (service_view_)
    return 0;  // Closing the client never joins service jobs.
  return Core()->GetActiveWorksCount();
}

BOOL CBackUpDlg::ConfirmBusyExit() {
  return Core()->GetLanguage()->Question(BYTE(0x02));
}

void CBackUpDlg::MinimizeAppWindow() {
  WndMinimize();
}

void CBackUpDlg::ShowAppWindow() {
  WndShow();
}

void CBackUpDlg::OpenHelpPage(LPCWSTR path) {
  ShellExecute(GetDesktopWindow()->m_hWnd, L"open", L"HH.EXE", path, nullptr, SW_SHOWDEFAULT);
}

BOOL CBackUpDlg::PreTranslateMessage(MSG* message) {
  if (message->message == WM_KEYDOWN) {
    if (message->wParam == VK_ESCAPE) {
      MinimizeAppWindow();
      return TRUE;
    }
    if (message->wParam == VK_TAB) {
      return CEResizeDialog::PreTranslateMessage(message);
    }
  }
  if (message->message == MSG_SHOWWINDOW) {
    ShowAppWindow();
    return TRUE;
  }
  return CEResizeDialog::PreTranslateMessage(message);
}

void CBackUpDlg::DispatchEvent(const EventData& data) {
  if (Core()->ClientOnly())
    return;
  if (Core()->GetSchedules()->Check(data, [this](Schedule* schedule) {
        schedules_list_.CtrlDeleteItem(schedule);
      })) {
    ChangeListSelection();
    SaveApplicationSettings();
  }
}

LRESULT CBackUpDlg::OnDeviceChange(WPARAM wParam, LPARAM lParam) {
  if (Core()->ClientOnly())
    return 0;
  const auto events = device_events_.ReadNotification(static_cast<UINT>(wParam), reinterpret_cast<const DEV_BROADCAST_HDR*>(lParam));
  for (const EventData& data : events) {
    CString format, message;
    Core()->GetLanguage()->GetString(
        data.message == DBT_DEVICEARRIVAL ? LNG_MESSAGE_DEVICE_CONNECTED_NAME_DISK : LNG_MESSAGE_DEVICE_DISCONNECTED_NAME_DISK, &format);
    message.Format(format.GetString(), data.message_data_name.c_str(), data.message_data.c_str());
    Core()->GetMessages()->AddMessage(message, MICON_DEVICE);
    DispatchEvent(data);
  }
  return 0;
}

void CBackUpDlg::OnOK() {
}

void CBackUpDlg::OnCancel() {
  if ((!Core()->GetInterfaceSet()->ask_before_exit_) || (Core()->GetLanguage()->Question(BYTE(0x00)))) {
    if (OnExitDialog()) {
      access_messages_ = FALSE;
      CEResizeDialog::OnCancel();
    }
  }
}

BOOL CBackUpDlg::OnExitDialog() {
  allow_timer_ = FALSE;
  if (!service_view_ && JobCount() > 0) {
    if (!Core()->GetRunTimeSet()->shutdown_in_progress_) {
      if (!ConfirmBusyExit()) {
        allow_timer_ = TRUE;
        return FALSE;
      }
    }
  }

  KillTimer(timer_);
  if (service_view_)
    service_view_->Stop();
  StopUpdater();

  if (Core()->GetInterfaceSet()->system_tray_icon_) {
    UpdateTray(NIM_DELETE, Core()->GetImages()->GetIconTray(FALSE), BACKUPTIME);
  }

  CString text;
  Core()->GetLanguage()->GetString(LNG_MESSAGE_BACKUPTIME_CLOSED, &text);
  Core()->GetMessages()->AddMessage(text, MICON_INFO);
  SaveApplicationSettings();

  return TRUE;
}

BOOL CBackUpDlg::OnQueryEndSession() {
  return OnExitDialog();
}

void CBackUpDlg::OnRclickList(NMHDR* /*pNMHDR*/, LRESULT* result) {
  if (service_view_) {
    service_view_->ContextMenu();
    *result = 0;
    return;
  }
  EntryPointer entry = AbstractContainer::GetEntryFromList(GetCurrentListCtrl());
  CMenu menu;
  menu.CreatePopupMenu();
  POINT point;
  RECT rect;
  GetCursorPos(&point);
  int selected_item;
  if (entry != NULL) {
    point.y = 0;
    GetCurrentListCtrl()->GetWindowRect(&rect);
    point.y = rect.top;
    GetCurrentListCtrl()->GetSelectedItem(selected_item);
    GetCurrentListCtrl()->GetItemRect(selected_item, &rect, LVIR_LABEL);
    point.y += rect.bottom + 1;
  }
  selected_item = tab_ctrl_.GetCurSel();

  switch (selected_item) {
    case 0: {
      if (Core()->GetLanguage()->GetMenu(LNG_GROUP_SCHEDULE_MENU, &menu)) {
        if (entry == NULL) {
          menu.EnableMenuItem(ID_SCHEDULE_COPY, MF_GRAYED);
          menu.EnableMenuItem(ID_SCHEDULE_EDIT, MF_GRAYED);
          menu.EnableMenuItem(ID_SCHEDULE_RUN, MF_GRAYED);
          menu.EnableMenuItem(ID_SCHEDULE_DELETE, MF_GRAYED);
        }
        SetForegroundWindow();
        int menu_selected =
            TrackPopupMenuEx(menu.GetSafeHmenu(), TPM_LEFTALIGN | TPM_TOPALIGN | TPM_RETURNCMD, point.x, point.y, GetSafeHwnd(), NULL);
        if (menu_selected) {
          switch (menu_selected) {
            case ID_SCHEDULE_NEW:
              OnButtonNew();
              break;
            case ID_SCHEDULE_COPY:
              Core()->GetSchedules()->AddNewCopy(entry, GetCurrentListCtrl());
              SaveApplicationSettings();
              break;
            case ID_SCHEDULE_EDIT:
              OnButtonEdit();
              break;
            case ID_SCHEDULE_RUN:
              OnButtonRunnow();
              break;
            case ID_SCHEDULE_RUN_ALL:
              RunAllSchedules();
              break;
            case ID_SCHEDULE_DELETE:
              OnButtonDelete();
              break;
          }
        }
      }
    }

    break;
    case 1:
      break;
    case 2:
      break;
  };

  *result = 0;
}

void CBackUpDlg::UpdateTray(DWORD command, HICON icon, LPCWSTR text) {
  Tray(command, icon, text);
}

HWND CBackUpDlg::ShellTrayWindow() {
  return ::FindWindow(L"Shell_TrayWnd", L"");
}

void CBackUpDlg::RunAllSchedules() {
  if (service_view_) {
    service_view_->RunAll();
    return;
  }
  if (Core()->ClientOnly())
    return;
  auto* schedule = dynamic_cast<Schedule*>(Core()->GetSchedules()->GetFirstEntry());
  while (schedule) {
    CString format, message;
    Core()->GetLanguage()->GetString(LNG_MESSAGE_SCHEDULE_MANUAL_ACTIVATION, &format);
    message.Format(format, schedule->GetAlias());
    Core()->GetMessages()->AddMessage(message, MICON_WARNING);
    schedule->StartActions();
    schedule = dynamic_cast<Schedule*>(Core()->GetSchedules()->GetNextEntry());
  }
  SaveApplicationSettings();
}
