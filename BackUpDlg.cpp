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

#define THIS_WND 0x03

DWORD gControls003[] = {0x0310, IDC_03_BUTTON_NEW, 0x0311, IDC_03_BUTTON_RUNNOW, 0x0312, IDC_03_BUTTON_SETTING, 0};

DWORD gToolTips003[] = {0xA301,
                        IDC_03_BUTTON_NEW,
                        0xA302,
                        IDC_03_BUTTON_EDIT,
                        0xA303,
                        IDC_03_BUTTON_DELETE,
                        0xA304,
                        IDC_03_BUTTON_RUNNOW,
                        0xA305,
                        IDC_03_BUTTON_SETTING,
                        0xA306,
                        IDC_03_BUTTON_HELP,
                        0xA307,
                        IDC_03_BUTTON_ABOUT,
                        0xA308,
                        IDC_03_STATIC_STATUS,
                        0};

#include "CEUpdaterDlg.h"

CBackUpDlg::CBackUpDlg(CWnd* pParent /*=NULL*/) : CEResizeDialog(CBackUpDlg::IDD, pParent) {
  m_boolMainWindow = TRUE;
  SetWindowSettingsStructure(&Core()->GetWindowsSet()->m_stMainWindow);
  //{{AFX_DATA_INIT( CBackUpDlg )
  //}}AFX_DATA_INIT
  m_boolAllowTimer = TRUE;
  mp_dwordToolTips = gToolTips003;
  m_dwordSelectedListCtrl = 0;
  m_boolAccessMessages = FALSE;
  m_ceUpdaterService.CheckForUpdates();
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

void CBackUpDlg::DoDataExchange(CDataExchange* pDX) {
  CEResizeDialog::DoDataExchange(pDX);
  //{{AFX_DATA_MAP( CBackUpDlg )
  DDX_Control(pDX, IDC_03_BUTTON_SETTING, m_ctrlButtonSettings);
  DDX_Control(pDX, IDC_03_BUTTON_RUNNOW, m_ctrlButtonRun);
  DDX_Control(pDX, IDC_03_BUTTON_HELP, m_ctrlButtonHelp);
  DDX_Control(pDX, IDC_03_BUTTON_NEW, m_ctrlButtonNew);
  DDX_Control(pDX, IDC_03_BUTTON_EDIT, m_ctrlButtonEdit);
  DDX_Control(pDX, IDC_03_BUTTON_DELETE, m_ctrlButtonDelete);
  DDX_Control(pDX, IDC_03_BUTTON_ABOUT, m_ctrlButtonAbout);
  DDX_Control(pDX, IDC_03_LIST_SCHEDULES, m_mfcListCtrlSchedules);
  DDX_Control(pDX, IDC_03_LIST_ACTIONS, m_mfcListCtrlActions);
  DDX_Control(pDX, IDC_03_LIST_LOG, m_mfcListCtrlLog);
  DDX_Control(pDX, IDC_03_TAB_MAIN, m_mfcTabCtrl);
  //}}AFX_DATA_MAP
}

BEGIN_MESSAGE_MAP(CBackUpDlg, CEResizeDialog)
//{{AFX_MSG_MAP( CBackUpDlg )
//	ON_WM_ERASEBKGND()
ON_WM_PAINT()
ON_BN_CLICKED(IDC_03_BUTTON_NEW, OnButtonNew)
ON_BN_CLICKED(IDC_03_BUTTON_ABOUT, OnButtonAbout)
ON_NOTIFY(TCN_SELCHANGE, IDC_03_TAB_MAIN, OnSelectChangeTab)
ON_BN_CLICKED(IDC_03_BUTTON_EDIT, OnButtonEdit)
ON_WM_TIMER()
ON_NOTIFY(NM_DBLCLK, IDC_03_LIST_SCHEDULES, OnDblClickList)
ON_NOTIFY(LVN_ITEMCHANGED, IDC_03_LIST_SCHEDULES, OnChangedListItem)
ON_NOTIFY(NM_RCLICK, IDC_03_LIST_SCHEDULES, OnRclickList)
ON_NOTIFY(NM_DBLCLK, IDC_03_LIST_ACTIONS, OnDblClickList)
ON_NOTIFY(LVN_ITEMCHANGED, IDC_03_LIST_ACTIONS, OnChangedListItem)
ON_NOTIFY(NM_RCLICK, IDC_03_LIST_ACTIONS, OnRclickList)
ON_NOTIFY(NM_DBLCLK, IDC_03_LIST_LOG, OnDblClickList)
ON_NOTIFY(LVN_ITEMCHANGED, IDC_03_LIST_LOG, OnChangedListItem)
ON_NOTIFY(NM_RCLICK, IDC_03_LIST_LOG, OnRclickList)
ON_BN_CLICKED(IDC_03_BUTTON_DELETE, OnButtonDelete)
ON_BN_CLICKED(IDC_03_BUTTON_RUNNOW, OnButtonRunnow)
ON_BN_CLICKED(IDC_03_BUTTON_SETTING, OnButtonSetting)
ON_BN_CLICKED(IDC_03_BUTTON_HELP, OnButtonHelp)
ON_MESSAGE(WM_DEVICECHANGE, OnDeviceChange)
ON_WM_QUERYENDSESSION()
//}}AFX_MSG_MAP
END_MESSAGE_MAP()

BOOL CBackUpDlg::OnInitDialog() {
  CEResizeDialog::OnInitDialog();
  if (!Core()->ClientOnly())
    device_events_.Prime(GetLogicalDrives());

  m_ctrlButtonSettings.SetIcon(IDI_TOOLBAR_SETTINGS);
  m_ctrlButtonRun.SetIcon(IDI_TOOLBAR_RUN);
  m_ctrlButtonHelp.SetIcon(IDI_TOOLBAR_HELP);
  m_ctrlButtonNew.SetIcon(IDI_TOOLBAR_NEW);
  m_ctrlButtonEdit.SetIcon(IDI_TOOLBAR_EDIT);
  m_ctrlButtonDelete.SetIcon(IDI_TOOLBAR_DELETE);
  m_ctrlButtonAbout.SetIcon(IDI_TOOLBAR_ABOUT);
  m_mfcTabCtrl.SetImageList(Core()->GetImages()->GetSmallImagesList());

  CString l_csString;
  TCITEM l_stTcItem;
  l_stTcItem.mask = TCIF_TEXT | TCIF_IMAGE;
  Core()->GetLanguage()->GetString(0x03, 0x00, &l_csString);
  l_stTcItem.pszText = LPWSTR(LPCWSTR(l_csString));
  l_stTcItem.iImage = ICON_SCHEDULES;
  m_mfcTabCtrl.InsertItem(0, &l_stTcItem);
  Core()->GetLanguage()->GetString(0x03, 0x01, &l_csString);
  l_stTcItem.pszText = LPWSTR(LPCWSTR(l_csString));
  l_stTcItem.iImage = ICON_ACTIONS;
  m_mfcTabCtrl.InsertItem(1, &l_stTcItem);
  Core()->GetLanguage()->GetString(0x03, 0x02, &l_csString);
  l_stTcItem.pszText = LPWSTR(LPCWSTR(l_csString));
  l_stTcItem.iImage = ICON_MESSAGES;
  m_mfcTabCtrl.InsertItem(2, &l_stTcItem);

  if (Core()->ClientOnly()) {
    service_view_ = std::make_unique<backup::ui::ServiceView>(*this, ServiceExchange());
    service_view_->Initialize();
    ChangeTab(0);
    m_intTimer = SetTimer(IDT_MAIN_REFRESH, 250, nullptr);
    Core()->GetLanguage()->OnInitWindow(this, gControls003);
    m_boolTrayIconType = FALSE;
    if (Core()->GetInterfaceSet()->systemTrayIcon)
      UpdateTray(NIM_ADD, Core()->GetImages()->GetIconTray(FALSE), BACKUPTIME);
    if (Core()->GetInterfaceSet()->runMinimized)
      MinimizeAppWindow();
    else
      ShowAppWindow();
    return TRUE;
  }
  Core()->GetSchedules()->AddListCtrlColumns(&m_mfcListCtrlSchedules, FALSE);
  Core()->GetSchedules()->AddItemsToListCtrl(&m_mfcListCtrlSchedules);
  Core()->GetActions()->AddListCtrlColumns(&m_mfcListCtrlActions, FALSE);
  Core()->GetActions()->AddItemsToListCtrl(&m_mfcListCtrlActions);
  Core()->GetMessages()->AddListCtrlColumns(&m_mfcListCtrlLog, FALSE);
  Core()->GetMessages()->AddItemsToListCtrl(&m_mfcListCtrlLog);

  ChangeTab(0);

  m_intTimer = SetTimer(IDT_MAIN_REFRESH, 900, NULL);

  Core()->GetLanguage()->PrintActiveLanguage();
  Core()->GetLanguage()->GetString(0x00, 0x0B, &l_csString);  // startup
  Core()->GetMessages()->AddMessage(l_csString);

  if (!Core()->GetRunTimeSet()->m_boolPrivelegiesForShutdown) {
    Core()->GetLanguage()->GetString(0x00, 0x28, &l_csString);  // startup
    Core()->GetMessages()->AddMessage(l_csString, MICON_ERROR);
  }

  if (Core()->GetInterfaceSet()->systemTrayIcon) {
    m_boolTrayIconType = FALSE;
    UpdateTray(NIM_ADD, Core()->GetImages()->GetIconTray(m_boolTrayIconType), BACKUPTIME);
  }

  if (Core()->GetInterfaceSet()->runMinimized) {
    MinimizeAppWindow();
  } else {
    ShowAppWindow();
  }

  Core()->GetLanguage()->OnInitWindow(this, gControls003);

  m_boolAccessMessages = TRUE;

  // register for device change notifications
  HDEVNOTIFY hDevNotify;
  DEV_BROADCAST_DEVICEINTERFACE NotificationFilter;
  ZeroMemory(&NotificationFilter, sizeof(NotificationFilter));
  NotificationFilter.dbcc_size = sizeof(DEV_BROADCAST_DEVICEINTERFACE);
  NotificationFilter.dbcc_devicetype = DBT_DEVTYP_DEVICEINTERFACE;
  for (int i = 0; i < sizeof(GUID_DEVINTERFACE_LIST) / sizeof(GUID); i++) {
    NotificationFilter.dbcc_classguid = GUID_DEVINTERFACE_LIST[i];
    hDevNotify = RegisterDeviceNotification(this->GetSafeHwnd(), &NotificationFilter, DEVICE_NOTIFY_WINDOW_HANDLE);
    if (!hDevNotify) {
      // AfxMessageBox( CString( "Can't register device notification " ), MB_ICONEXCLAMATION );
      // return FALSE;
    }
  }

  return TRUE;
}

void CBackUpDlg::OnSelectChangeTab(NMHDR* pNMHDR, LRESULT* pResult) {
  int l_intSelected = TabCtrl_GetCurSel(pNMHDR->hwndFrom);
  ChangeTab(l_intSelected);
  *pResult = 0;
}

void CBackUpDlg::ChangeTab(const int l_intSelected) {
  switch (l_intSelected) {
    case 0:
      EnableControl(TRUE, IDC_03_BUTTON_NEW);
      m_mfcListCtrlActions.ShowWindow(SW_HIDE);
      m_mfcListCtrlLog.ShowWindow(SW_HIDE);
      m_mfcListCtrlSchedules.ShowWindow(SW_SHOW);
      m_dwordSelectedListCtrl = 0;
      break;
    case 1:
      EnableControl(FALSE, IDC_03_BUTTON_NEW);
      m_mfcListCtrlLog.ShowWindow(SW_HIDE);
      m_mfcListCtrlSchedules.ShowWindow(SW_HIDE);
      m_mfcListCtrlActions.ShowWindow(SW_SHOW);
      m_dwordSelectedListCtrl = 1;
      break;
    case 2:
      EnableControl(FALSE, IDC_03_BUTTON_NEW);
      m_mfcListCtrlSchedules.ShowWindow(SW_HIDE);
      m_mfcListCtrlActions.ShowWindow(SW_HIDE);
      m_mfcListCtrlLog.ShowWindow(SW_SHOW);
      m_dwordSelectedListCtrl = 2;
      int l_intCount = m_mfcListCtrlLog.GetItemCount();
      if (l_intCount > 0) {
        m_mfcListCtrlLog.EnsureVisible(l_intCount - 1, FALSE);
      }
      break;
  };

  ChangeListSelection();
  GetCurrentListCtrl()->CheckColumnsWidth();
  GetCurrentListCtrl()->Invalidate();    // to guarantee repaint
  GetCurrentListCtrl()->UpdateWindow();  // repaint now ( optional )
}

CEListCtrl* CBackUpDlg::GetCurrentListCtrl() {
  CEListCtrl* lp_ctrlCurrentList;

  if (m_dwordSelectedListCtrl == 0) {
    lp_ctrlCurrentList = &m_mfcListCtrlSchedules;
  } else if (m_dwordSelectedListCtrl == 1) {
    lp_ctrlCurrentList = &m_mfcListCtrlActions;
  } else {
    lp_ctrlCurrentList = &m_mfcListCtrlLog;
  }

  return lp_ctrlCurrentList;
}

void CBackUpDlg::TrayRightClick() {
  switch (Core()->GetLanguage()->ShowMenu(0xF0, this)) {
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
  if (m_mfcTabCtrl.GetCurSel() == 0) {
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
  switch (m_mfcTabCtrl.GetCurSel()) {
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
  if (m_mfcTabCtrl.GetCurSel() == 0) {
    Core()->GetSchedules()->DeleteEntryPlus(GetCurrentListCtrl());
    SaveApplicationSettings();
  };
}

void CBackUpDlg::OnDblClickList(NMHDR* /*pNMHDR*/, LRESULT* pResult) {
  OnButtonEdit();
  *pResult = 0;
}

void CBackUpDlg::OnPaint() {
  if (IsIconic()) {
    CPaintDC dc(this);  // device context for painting
    SendMessage(WM_ICONERASEBKGND, (WPARAM)dc.GetSafeHdc(), 0);
    // Center icon in client rectangle
    int cxIcon = GetSystemMetrics(SM_CXICON);
    int cyIcon = GetSystemMetrics(SM_CYICON);
    CRect rect;
    GetClientRect(&rect);
    int x = (rect.Width() - cxIcon + 1) / 2;
    int y = (rect.Height() - cyIcon + 1) / 2;
    // Draw the icon
    dc.DrawIcon(x, y, Core()->GetMainIcon());
  } else {
    CDialog::OnPaint();
  }
}

void CBackUpDlg::ReCalculateLayout() {
  CRect l_mfcRectCtrl;
  int l_intDx, l_intDy;
  GetNewOffset(l_intDx, l_intDy);
  MoveSizeSize(IDC_03_TAB_MAIN, l_intDx, l_intDy);
  MoveSizeSize(IDC_03_LIST_SCHEDULES, l_intDx, l_intDy);
  MoveSizeSize(IDC_03_LIST_ACTIONS, l_intDx, l_intDy);
  MoveSizeSize(IDC_03_LIST_LOG, l_intDx, l_intDy);
  MoveSizeTopWidth(IDC_03_STATIC_STATUS, l_intDy, l_intDx);
  MoveSizeLeft(IDC_03_STATIC_SEPARATOR, l_intDx);
  MoveSizeLeft(IDC_03_BUTTON_HELP, l_intDx);
  MoveSizeLeft(IDC_03_BUTTON_ABOUT, l_intDx);
  MoveSizeWidth(IDC_03_STATIC_TOOLBAR, l_intDx);
  MoveSizeWidth(IDC_03_STATIC_TOOLBAR2, l_intDx);
  InvalidateAllControls();
}

void CBackUpDlg::OnTimer(UINT_PTR nIDEvent) {
  if (service_view_) {
    if (!m_boolAllowTimer)
      return;
    m_boolAllowTimer = FALSE;

    struct RestoreClientTimer {
      BOOL& allowed;

      ~RestoreClientTimer() {
        allowed = TRUE;
      }
    } restore{m_boolAllowTimer};

    service_view_->Tick();
    PollUpdater();
    CEResizeDialog::OnTimer(nIDEvent);
    return;
  }
  backup::ui::DrainNativeReports(Core());
  if (m_boolAllowTimer) {
    m_boolAllowTimer = FALSE;

    struct RestoreTimer {
      BOOL& allowed;

      ~RestoreTimer() {
        allowed = TRUE;
      }
    } restore_timer{m_boolAllowTimer};

    const EVENT_DATA data = ReadTimerEvent();
    DispatchEvent(data);

    // Core()->GetSchedules()->Check( &l_mfcTimeCheck );
    Core()->GetJobs()->FreeMemory();
    PollUpdater();

    CString l_csTemp, l_csMessage;
    Core()->GetLanguage()->GetString(0x00, 0x0E, &l_csTemp);  // Status bar info
    l_csMessage.Format(l_csTemp, Core()->GetSchedules()->GetEntriesCount(), JobCount());
    l_csMessage = _T( " " ) + l_csMessage;
    SetDlgItemText(IDC_03_STATIC_STATUS, l_csMessage);

    if (Core()->GetInterfaceSet()->systemTrayIcon) {
      HWND l_hWndTray = ShellTrayWindow();
      if (Core()->GetRunTimeSet()->m_hSystemTrayWnd != l_hWndTray) {
        m_boolTrayIconType = FALSE;
        systemTrayIcon = FALSE;
        UpdateTray(NIM_ADD, Core()->GetImages()->GetIconTray(m_boolTrayIconType), BACKUPTIME);
        Core()->GetRunTimeSet()->m_hSystemTrayWnd = l_hWndTray;
      }
      if (JobCount() > 0) {
        if (!m_boolTrayIconType) {
          m_boolTrayIconType = TRUE;
          UpdateTray(NIM_MODIFY, Core()->GetImages()->GetIconTray(m_boolTrayIconType), BACKUPTIME);
        }
      } else {
        if (m_boolTrayIconType) {
          m_boolTrayIconType = FALSE;
          UpdateTray(NIM_MODIFY, Core()->GetImages()->GetIconTray(m_boolTrayIconType), BACKUPTIME);
        }
      }
    }
    m_boolAllowTimer = TRUE;
  }

  if (m_boolAccessMessages) {
    std::lock_guard<std::recursive_mutex> lock(*Core()->GetMessages()->GetCriticalSection());
    if (Core()->GetMessages()->IsUpdated()) {
      Core()->GetMessages()->CleanUp(&m_mfcListCtrlLog);
      Core()->GetMessages()->AutoAdd(&m_mfcListCtrlLog);
    }
  }

  CEResizeDialog::OnTimer(nIDEvent);
}

void CBackUpDlg::OnChangedListItem(NMHDR* /*pNMHDR*/, LRESULT* pResult) {
  ChangeListSelection();
  *pResult = 0;
}

void CBackUpDlg::OnButtonRunnow() {
  if (service_view_) {
    service_view_->Run();
    return;
  }
  LPSCHEDULE lp_ceSchedule = dynamic_cast<LPSCHEDULE>(AbstractContainer::GetEntryFromList(GetCurrentListCtrl()));
  if (lp_ceSchedule != NULL) {
    CString l_csText, l_csMessage;
    Core()->GetLanguage()->GetString(0x00, 0x0D, &l_csText);
    l_csMessage.Format(l_csText, lp_ceSchedule->GetAlias());
    Core()->GetMessages()->AddMessage(l_csMessage, MICON_WARNING);
    lp_ceSchedule->StartActions();
    SaveApplicationSettings();
  }
}

void CBackUpDlg::OnButtonSetting() {
  CESettingsDlg l_mfcSettingsDlg;
  BOOL l_boolTray = Core()->GetInterfaceSet()->systemTrayIcon;
  if (l_mfcSettingsDlg.DoModal() == IDOK) {
    if (l_boolTray != Core()->GetInterfaceSet()->systemTrayIcon) {
      if (Core()->GetInterfaceSet()->systemTrayIcon) {
        m_boolTrayIconType = FALSE;
        UpdateTray(NIM_ADD, Core()->GetImages()->GetIconTray(m_boolTrayIconType), BACKUPTIME);
      } else {
        UpdateTray(NIM_DELETE, Core()->GetImages()->GetIconTray(m_boolTrayIconType), BACKUPTIME);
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

EVENT_DATA CBackUpDlg::ReadTimerEvent() {
  EVENT_DATA data;
  data.type = TYPE_EVENT_TIME;
  return data;
}

void CBackUpDlg::PollUpdater() {
  m_ceUpdaterService.Poll(this);
}

void CBackUpDlg::StopUpdater() {
  m_ceUpdaterService.Shutdown();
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

BOOL CBackUpDlg::PreTranslateMessage(MSG* pMsg) {
  if (pMsg->message == WM_KEYDOWN) {
    if (pMsg->wParam == VK_ESCAPE) {
      MinimizeAppWindow();
      return TRUE;
    }
    if (pMsg->wParam == VK_TAB) {
      return CEResizeDialog::PreTranslateMessage(pMsg);
    }
  }
  if (pMsg->message == MSG_SHOWWINDOW) {
    ShowAppWindow();
    return TRUE;
  }
  return CEResizeDialog::PreTranslateMessage(pMsg);
}

void CBackUpDlg::DispatchEvent(const EVENT_DATA& data) {
  if (Core()->ClientOnly())
    return;
  if (Core()->GetSchedules()->Check(data, [this](Schedule* schedule) {
        m_mfcListCtrlSchedules.CtrlDeleteItem(schedule);
      })) {
    ChangeListSelection();
    SaveApplicationSettings();
  }
}

LRESULT CBackUpDlg::OnDeviceChange(WPARAM wParam, LPARAM lParam) {
  if (Core()->ClientOnly())
    return 0;
  const auto events = device_events_.ReadNotification(static_cast<UINT>(wParam), reinterpret_cast<const DEV_BROADCAST_HDR*>(lParam));
  for (const EVENT_DATA& data : events) {
    CString format, message;
    Core()->GetLanguage()->GetString(0, data.message == DBT_DEVICEARRIVAL ? 0x21 : 0x22, &format);
    message.Format(format.GetString(), data.messageDataName.c_str(), data.messageData.c_str());
    Core()->GetMessages()->AddMessage(message, MICON_DEVICE);
    DispatchEvent(data);
  }
  return 0;
}

void CBackUpDlg::OnOK() {
}

void CBackUpDlg::OnCancel() {
  if ((!Core()->GetInterfaceSet()->askBeforeExit) || (Core()->GetLanguage()->Question(BYTE(0x00)))) {
    if (OnExitDialog()) {
      m_boolAccessMessages = FALSE;
      CEResizeDialog::OnCancel();
    }
  }
}

BOOL CBackUpDlg::OnExitDialog() {
  m_boolAllowTimer = FALSE;
  if (!service_view_ && JobCount() > 0) {
    if (!Core()->GetRunTimeSet()->m_boolSilentForShutdown) {
      if (!ConfirmBusyExit()) {
        m_boolAllowTimer = TRUE;
        return FALSE;
      }
    }
  }

  KillTimer(m_intTimer);
  if (service_view_)
    service_view_->Stop();
  StopUpdater();

  if (Core()->GetInterfaceSet()->systemTrayIcon) {
    UpdateTray(NIM_DELETE, Core()->GetImages()->GetIconTray(FALSE), BACKUPTIME);
  }

  CString l_csText;
  Core()->GetLanguage()->GetString(0x00, 0x0C, &l_csText);
  Core()->GetMessages()->AddMessage(l_csText, MICON_INFO);
  SaveApplicationSettings();

  return TRUE;
}

BOOL CBackUpDlg::OnQueryEndSession() {
  return OnExitDialog();
}

void CBackUpDlg::OnRclickList(NMHDR* /*pNMHDR*/, LRESULT* pResult) {
  if (service_view_) {
    service_view_->ContextMenu();
    *pResult = 0;
    return;
  }
  LPENTRY entryPtr = AbstractContainer::GetEntryFromList(GetCurrentListCtrl());
  CMenu l_mfcMenu;
  l_mfcMenu.CreatePopupMenu();
  POINT l_stPoint;
  RECT l_stRect;
  GetCursorPos(&l_stPoint);
  int selected_item;
  if (entryPtr != NULL) {
    l_stPoint.y = 0;
    GetCurrentListCtrl()->GetWindowRect(&l_stRect);
    l_stPoint.y = l_stRect.top;
    GetCurrentListCtrl()->GetSelectedItem(selected_item);
    GetCurrentListCtrl()->GetItemRect(selected_item, &l_stRect, LVIR_LABEL);
    l_stPoint.y += l_stRect.bottom + 1;
  }
  selected_item = m_mfcTabCtrl.GetCurSel();

  switch (selected_item) {
    case 0: {
      if (Core()->GetLanguage()->GetMenu(0xF1, &l_mfcMenu)) {
        if (entryPtr == NULL) {
          l_mfcMenu.EnableMenuItem(ID_SCHEDULE_COPY, MF_GRAYED);
          l_mfcMenu.EnableMenuItem(ID_SCHEDULE_EDIT, MF_GRAYED);
          l_mfcMenu.EnableMenuItem(ID_SCHEDULE_RUN, MF_GRAYED);
          l_mfcMenu.EnableMenuItem(ID_SCHEDULE_DELETE, MF_GRAYED);
        }
        SetForegroundWindow();
        int menu_selected = TrackPopupMenuEx(
            l_mfcMenu.GetSafeHmenu(), TPM_LEFTALIGN | TPM_TOPALIGN | TPM_RETURNCMD, l_stPoint.x, l_stPoint.y, GetSafeHwnd(), NULL);
        if (menu_selected) {
          switch (menu_selected) {
            case ID_SCHEDULE_NEW:
              OnButtonNew();
              break;
            case ID_SCHEDULE_COPY:
              Core()->GetSchedules()->AddNewCopy(entryPtr, GetCurrentListCtrl());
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

  *pResult = 0;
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
    Core()->GetLanguage()->GetString(0, 0x0D, &format);
    message.Format(format, schedule->GetAlias());
    Core()->GetMessages()->AddMessage(message, MICON_WARNING);
    schedule->StartActions();
    schedule = dynamic_cast<Schedule*>(Core()->GetSchedules()->GetNextEntry());
  }
  SaveApplicationSettings();
}
