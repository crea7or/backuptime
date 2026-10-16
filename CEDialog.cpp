// Document modified at : Sunday, January 24, 2010 4:10:59 AM , by user : Pavel Sokolov , from computer : CREA7OR
// CEDialog.cpp : implementation file
#include "stdafx.h"

#include "CEDialog.h"

#include <afxpriv.h>

#include "AboutDlg.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

CEDialog::CEDialog(UINT dialog_id, CWnd* parent_window /*=NULL*/) : CDialog(dialog_id, parent_window) {
  main_window_ = FALSE;
  //{{AFX_DATA_INIT( CEDialog )
  // NOTE: the ClassWizard will add member initialization here
  //}}AFX_DATA_INIT
  hidden_window_ = FALSE;
  system_tray_icon_ = FALSE;
  allow_resize_ = FALSE;
  tool_tips_ = NULL;
}

void CEDialog::DoDataExchange(CDataExchange* data_exchange) {
  CDialog::DoDataExchange(data_exchange);
  //{{AFX_DATA_MAP( CEDialog )
  // NOTE: the ClassWizard will add DDX and DDV calls here
  //}}AFX_DATA_MAP
}

BEGIN_MESSAGE_MAP(CEDialog, CDialog)
//{{AFX_MSG_MAP( CEDialog )
ON_WM_GETMINMAXINFO()
ON_WM_SYSCOMMAND()
ON_WM_QUERYDRAGICON()
ON_MESSAGE(MSG_NOTIFYICON, &CEDialog::TrayIconNotify)  // message mapped to function
//}}AFX_MSG_MAP
END_MESSAGE_MAP()

INT_PTR CEDialog::DoModal() {
  // can be constructed with a resource template or InitModalIndirect
  ASSERT(m_lpszTemplateName != NULL || m_hDialogTemplate != NULL || m_lpDialogTemplate != NULL);
  // load resource as necessary
  LPCDLGTEMPLATE lp_dialog_template = m_lpDialogTemplate;
  HGLOBAL h_dialog_template = m_hDialogTemplate;
  HINSTANCE h_inst = AfxGetResourceHandle();
  if (m_lpszTemplateName != NULL) {
    h_inst = AfxFindResourceHandle(m_lpszTemplateName, RT_DIALOG);
    HRSRC h_resource = ::FindResource(h_inst, m_lpszTemplateName, RT_DIALOG);
    h_dialog_template = LoadResource(h_inst, h_resource);
  }
  if (h_dialog_template != NULL) {
    lp_dialog_template = (LPCDLGTEMPLATE)LockResource(h_dialog_template);
  }
  // return -1 in case of failure to load the dialog template resource
  if (lp_dialog_template == NULL) {
    return -1;
  }
  // disable parent ( before creating dialog )
  HWND h_wnd_parent = PreModal();
  AfxUnhookWindowCreate();
  BOOL b_enable_parent = FALSE;
  if (h_wnd_parent != NULL && ::IsWindowEnabled(h_wnd_parent)) {
    ::EnableWindow(h_wnd_parent, FALSE);
    b_enable_parent = TRUE;
  }
  TRY {
    // create modeless dialog
    AfxHookWindowCreate(this);
    if (CreateDlgIndirect(lp_dialog_template, CWnd::FromHandle(h_wnd_parent), h_inst)) {
      if (m_nFlags & WF_CONTINUEMODAL) {
        // enter modal loop
        // DWORD dwFlags = MLF_SHOWONIDLE;
        DWORD dw_flags = 0;
        if (GetStyle() & DS_NOIDLEMSG) {
          dw_flags |= MLF_NOIDLEMSG;
        }
        VERIFY(RunModalLoop(dw_flags) == m_nModalResult);
      }

      // hide the window before enabling the parent, etc.
      if (m_hWnd != NULL) {
        SetWindowPos(NULL, 0, 0, 0, 0, SWP_HIDEWINDOW | SWP_NOSIZE | SWP_NOMOVE | SWP_NOACTIVATE | SWP_NOZORDER);
      }
    }
  }
  CATCH_ALL(e) {
    e->Delete();  // DELETE_EXCEPTION( e );
    m_nModalResult = -1;
  }
  END_CATCH_ALL

  if (b_enable_parent) {
    ::EnableWindow(h_wnd_parent, TRUE);
  }
  if (h_wnd_parent != NULL && ::GetActiveWindow() == m_hWnd) {
    ::SetActiveWindow(h_wnd_parent);
  }

  // destroy modal window
  DestroyWindow();
  PostModal();

  // unlock/free resources as necessary
  if (m_lpszTemplateName != NULL || m_hDialogTemplate != NULL) {
    UnlockResource(h_dialog_template);
  }
  if (m_lpszTemplateName != NULL) {
    FreeResource(h_dialog_template);
  }
  return m_nModalResult;
}

void CEDialog::EnableControl(const BOOL enable, const UINT ctrl_id) {
  GetDlgItem(ctrl_id)->EnableWindow(enable);
}

BOOL CEDialog::OnInitDialog() {
  CDialog::OnInitDialog();

  ASSERT((IDM_ABOUTBOX & 0xFFF0) == IDM_ABOUTBOX);
  ASSERT(IDM_ABOUTBOX < 0xF000);
  CMenu* p_sys_menu = GetSystemMenu(FALSE);
  if (p_sys_menu != NULL) {
    CString about_menu;
    Core()->GetLanguage()->GetString(LNG_MESSAGE_ABOUT_BACKUPTIME, &about_menu);
    if (!about_menu.IsEmpty()) {
      p_sys_menu->AppendMenu(MF_SEPARATOR);
      p_sys_menu->AppendMenu(MF_STRING, IDM_ABOUTBOX, about_menu);
    }
  }

  // Set the icon for this dialog.  The framework does this automatically
  //  when the application's main window is not a dialog
  SetIcon(Core()->GetMainIcon(), TRUE);   // Set big icon
  SetIcon(Core()->GetMainIcon(), FALSE);  // Set small icon

  EnableToolTips();

  if (!main_window_) {
    CenterWindow(GetOwner());
  }
  SendMessage(DM_REPOSITION);
  return TRUE;
}

void CEDialog::OnSysCommand(UINT n_id, LPARAM lParam) {
  if ((n_id & 0xFFF0) == IDM_ABOUTBOX) {
    ShowAboutBox();
  } else {
    CDialog::OnSysCommand(n_id, lParam);
    if (n_id == SC_MINIMIZE) {
      WndMinimize();
    }
  }
}

void CEDialog::ShowAboutBox() {
  CAboutDlg dlg_about;
  dlg_about.DoModal();
}

// The system calls this to obtain the cursor to display while the user drags
//  the minimized window.
HCURSOR CEDialog::OnQueryDragIcon() {
  return (HCURSOR)Core()->GetMainIcon();
}

void CEDialog::OnGetMinMaxInfo(MINMAXINFO* lp_mmi) {
  if (!allow_resize_) {
    CDialog::OnGetMinMaxInfo(lp_mmi);
  } else {
    lp_mmi->ptMinTrackSize.y = min_height_;
    lp_mmi->ptMinTrackSize.x = min_width_;
  }
}

void CEDialog::WndOnTop(const BOOL action) {
  if (action) {
    SetWindowPos(&wndTopMost, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_SHOWWINDOW);
  } else {
    SetWindowPos(&wndNoTopMost, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_SHOWWINDOW);
  }
}

void CEDialog::WndResetPosition() {
  SendMessage(DM_REPOSITION);
  WndShow();
}

void CEDialog::Tray(const DWORD msg_type, const HICON h_icon_at_index, LPCWSTR tool_tip) {
  if ((msg_type == NIM_DELETE) && (system_tray_icon_ == FALSE)) {
    return;
  }
  if ((msg_type == NIM_ADD) && (system_tray_icon_ == TRUE)) {
    return;
  }
  if (msg_type == NIM_ADD) {
    system_tray_icon_ = TRUE;
  }
  if (msg_type == NIM_DELETE) {
    system_tray_icon_ = FALSE;
  }
  NOTIFYICONDATA icon_data;
  icon_data.cbSize = sizeof(NOTIFYICONDATA);
  icon_data.hWnd = GetSafeHwnd();
  icon_data.uID = 100;
  icon_data.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP;
  icon_data.uCallbackMessage = MSG_NOTIFYICON;
  icon_data.hIcon = h_icon_at_index;
  lstrcpyn(icon_data.szTip, tool_tip != nullptr ? tool_tip : L"", static_cast<int>(_countof(icon_data.szTip)));
  Shell_NotifyIcon(msg_type, &icon_data);
}

LRESULT CEDialog::TrayIconNotify(WPARAM, LPARAM lParam) {
  switch (lParam) {
    case WM_LBUTTONDBLCLK:
      TrayLeftClick();
      break;
    case WM_RBUTTONDOWN:
      TrayRightClick();
      break;
      //	case WM_LBUTTONDOWN:
      //		TrayRightClick();
      //		break;
    default:
      break;
  }
  return 0;
}

void CEDialog::WndMinimize() {
  ShowWindow(SW_MINIMIZE);
  if (Core()->GetInterfaceSet()->system_tray_icon_) {
    ShowWindow(SW_HIDE);
  }
  hidden_window_ = TRUE;
}

void CEDialog::WndShow() {
  if (hidden_window_) {
    ShowWindow(SW_SHOW);
    ShowWindow(SW_RESTORE);
    SendMessage(DM_REPOSITION);
  } else {
    WndOnTop(TRUE);
    WndOnTop(FALSE);
  }
  hidden_window_ = FALSE;
}

void CEDialog::TrayLeftClick() {
  if (!IsOnScreen()) {
    WndShow();
  } else {
    WndMinimize();
  }
}

void CEDialog::TrayRightClick() {
}

BOOL CEDialog::IsOnScreen() {
  BOOL success = FALSE;
  WINDOWPLACEMENT wnd;
  GetWindowPlacement(&wnd);
  switch (wnd.showCmd) {
    case SW_SHOWMINIMIZED:
    case SW_SHOWMAXIMIZED:
      break;
    default:
      success = TRUE;
  }
  if (hidden_window_) {
    success = FALSE;
  }
  return success;
}

INT_PTR CEDialog::OnToolHitTest(CPoint point, TOOLINFO* tool_info) const {
  INT_PTR i_hit = CWnd::OnToolHitTest(point, tool_info);
  if (tool_info != NULL && tool_tips_ != NULL) {
    Core()->GetLanguage()->GetToolTip(tool_tips_, DWORD(i_hit), tool_info);
  }
  return i_hit;
}

#if !defined(SPI_GETSCREENSAVERRUNNING)
#define SPI_GETSCREENSAVERRUNNING 114
#endif !defined(SPI_GETSCREENSAVERRUNNING)

BOOL CEDialog::IsScreenSaver() {
  BOOL active;
  SystemParametersInfo(SPI_GETSCREENSAVERRUNNING, NULL, (LPVOID)&active, NULL);
  return active;
}

void CEDialog::WinHelp(DWORD /*dwData*/, UINT /*nCmd*/) {
  OnButtonHelp();
}
