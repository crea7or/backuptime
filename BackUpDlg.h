// Document modified at : Thursday, March 18, 2010 12:58:33 AM , by user : Pavel Sokolov , from computer : CREA7OR
// BackUpDlg.h : header file
#pragma once

#include "CEResizeDialog.h"
#include "CEUpdaterService.h"
#include "ui/service_view.h"

class CBackUpDlg : public CEResizeDialog {
  // Construction

 public:

  CBackUpDlg(CWnd* parent_window = NULL);  // standard constructor
  ~CBackUpDlg() override;

  // Dialog Data
  //{{AFX_DATA(CBackUpDlg)
  enum { IDD = IDD_03_BACKUPTIME };

  CButtonST button_settings_;
  CButtonST button_run_;
  CButtonST help_button_;
  CButtonST button_new_;
  CButtonST button_edit_;
  CButtonST button_delete_;
  CButtonST button_about_;

  CEListCtrl schedules_list_;
  CEListCtrl actions_list_;
  CEListCtrl messages_list_;

  CTabCtrl tab_ctrl_;
  //}}AFX_DATA

  // ClassWizard generated virtual function overrides
  //{{AFX_VIRTUAL(CBackUpDlg)

 public:

  BOOL PreTranslateMessage(MSG* message) override;

 protected:

  void DoDataExchange(CDataExchange* data_exchange) override;  // DDX/DDV support
  BOOL OnCommand(WPARAM wParam, LPARAM lParam) override;
  //}}AFX_VIRTUAL

 public:

  void TrayRightClick() override;

  // Implementation

 protected:

  BOOL access_messages_;

  void ChangeTab(const int selected);
  void ChangeListSelection();
  void ReCalculateLayout() override;
  BOOL OnExitDialog();
  CEListCtrl* GetCurrentListCtrl();

  CEUpdaterService updater_service_;
  DeviceEventDispatcher device_events_;
  void DispatchEvent(const EventData& data);
  virtual BOOL SaveApplicationSettings();
  virtual EventData ReadTimerEvent();
  virtual void PollUpdater();
  virtual void StopUpdater();
  virtual int JobCount();
  virtual BOOL ConfirmBusyExit();
  virtual void MinimizeAppWindow();
  virtual void ShowAppWindow();
  virtual void OpenHelpPage(LPCWSTR path);
  virtual void UpdateTray(DWORD command, HICON icon, LPCWSTR text);
  virtual HWND ShellTrayWindow();
  void RunAllSchedules();
  std::unique_ptr<backup::ui::ServiceView> service_view_;
  virtual backup::client::Exchange ServiceExchange();

 protected:

  DWORD selected_list_;

  UINT_PTR timer_;
  BOOL allow_timer_;
  BOOL tray_icon_type_;

  // Generated message map functions
  //{{AFX_MSG(CBackUpDlg)
  BOOL OnInitDialog() override;
  //	afx_msg BOOL OnEraseBkgnd(CDC* pDC);
  afx_msg LRESULT OnDeviceChange(WPARAM wParam, LPARAM lParam);
  afx_msg void OnPaint();
  afx_msg void OnButtonNew();
  afx_msg void OnButtonAbout();
  afx_msg void OnSelectChangeTab(NMHDR* notification, LRESULT* result);
  afx_msg void OnButtonEdit();
  afx_msg void OnTimer(UINT_PTR timer_id);
  afx_msg void OnDblClickList(NMHDR* notification, LRESULT* result);
  afx_msg void OnChangedListItem(NMHDR* notification, LRESULT* result);
  afx_msg void OnButtonDelete();
  afx_msg void OnButtonRunnow();
  afx_msg void OnButtonSetting();
  afx_msg void OnButtonHelp() override;
  void OnOK() override;
  void OnCancel() override;
  afx_msg BOOL OnQueryEndSession();
  afx_msg void OnRclickList(NMHDR* notification, LRESULT* result);
  //}}AFX_MSG
  DECLARE_MESSAGE_MAP()
};
