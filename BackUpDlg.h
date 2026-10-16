// Document modified at : Thursday, March 18, 2010 12:58:33 AM , by user : Pavel Sokolov , from computer : CREA7OR
// BackUpDlg.h : header file
#pragma once

#include "CEResizeDialog.h"
#include "CEUpdaterService.h"
#include "ui/service_view.h"

class CBackUpDlg : public CEResizeDialog {
  // Construction

 public:

  CBackUpDlg(CWnd* pParent = NULL);  // standard constructor
  ~CBackUpDlg() override;

  // Dialog Data
  //{{AFX_DATA(CBackUpDlg)
  enum { IDD = IDD_03_BACKUPTIME };

  CButtonST m_ctrlButtonSettings;
  CButtonST m_ctrlButtonRun;
  CButtonST m_ctrlButtonHelp;
  CButtonST m_ctrlButtonNew;
  CButtonST m_ctrlButtonEdit;
  CButtonST m_ctrlButtonDelete;
  CButtonST m_ctrlButtonAbout;

  CEListCtrl m_mfcListCtrlSchedules;
  CEListCtrl m_mfcListCtrlActions;
  CEListCtrl m_mfcListCtrlLog;

  CTabCtrl m_mfcTabCtrl;
  //}}AFX_DATA

  // ClassWizard generated virtual function overrides
  //{{AFX_VIRTUAL(CBackUpDlg)

 public:

  virtual BOOL PreTranslateMessage(MSG* pMsg);

 protected:

  virtual void DoDataExchange(CDataExchange* pDX);  // DDX/DDV support
  BOOL OnCommand(WPARAM wParam, LPARAM lParam) override;
  //}}AFX_VIRTUAL

 public:

  virtual void TrayRightClick();

  // Implementation

 protected:

  BOOL m_boolAccessMessages;

  void ChangeTab(const int l_intSelected);
  void ChangeListSelection();
  void ReCalculateLayout();
  BOOL OnExitDialog();
  CEListCtrl* GetCurrentListCtrl();

  CEUpdaterService m_ceUpdaterService;
  DeviceEventDispatcher device_events_;
  void DispatchEvent(const EVENT_DATA& data);
  virtual BOOL SaveApplicationSettings();
  virtual EVENT_DATA ReadTimerEvent();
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

  DWORD m_dwordSelectedListCtrl;

  UINT_PTR m_intTimer;
  BOOL m_boolAllowTimer;
  BOOL m_boolTrayIconType;

  // Generated message map functions
  //{{AFX_MSG(CBackUpDlg)
  virtual BOOL OnInitDialog();
  //	afx_msg BOOL OnEraseBkgnd(CDC* pDC);
  afx_msg LRESULT OnDeviceChange(WPARAM wParam, LPARAM lParam);
  afx_msg void OnPaint();
  afx_msg void OnButtonNew();
  afx_msg void OnButtonAbout();
  afx_msg void OnSelectChangeTab(NMHDR* pNMHDR, LRESULT* pResult);
  afx_msg void OnButtonEdit();
  afx_msg void OnTimer(UINT_PTR nIDEvent);
  afx_msg void OnDblClickList(NMHDR* pNMHDR, LRESULT* pResult);
  afx_msg void OnChangedListItem(NMHDR* pNMHDR, LRESULT* pResult);
  afx_msg void OnButtonDelete();
  afx_msg void OnButtonRunnow();
  afx_msg void OnButtonSetting();
  afx_msg void OnButtonHelp();
  virtual void OnOK();
  virtual void OnCancel();
  afx_msg BOOL OnQueryEndSession();
  afx_msg void OnRclickList(NMHDR* pNMHDR, LRESULT* pResult);
  //}}AFX_MSG
  DECLARE_MESSAGE_MAP()
};
