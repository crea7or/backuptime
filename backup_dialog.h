// Document modified at : Thursday, March 18, 2010 12:58:33 AM , by user : Pavel Sokolov , from computer : CREA7OR
// backup_dialog.h : header file
#pragma once

#include "resize_dialog.h"
#include "updater_service.h"
#include "schedule_runner.h"
#include <deque>

// The main window hosts the schedule runner: it feeds it time and device events and
// shows what the runner reports. Scheduling itself lives in ScheduleRunner.
class CBackUpDlg : public CEResizeDialog, public ScheduleRunnerHost
{
  // Construction
public:
  CBackUpDlg( CWnd* pParent = NULL );	// standard constructor
  ~CBackUpDlg() override;

// Dialog Data
  //{{AFX_DATA(CBackUpDlg)
  enum
  {
    IDD = IDD_03_BACKUPTIME
  };
  CButtonST	m_ctrlButtonSettings;
  CButtonST	m_ctrlButtonRun;
  CButtonST	m_ctrlButtonHelp;
  CButtonST	m_ctrlButtonNew;
  CButtonST	m_ctrlButtonEdit;
  CButtonST	m_ctrlButtonDelete;
  CButtonST	m_ctrlButtonAbout;

  CEListCtrl	m_mfcListCtrlSchedules;
  CEListCtrl	m_mfcListCtrlActions;
  CEListCtrl	m_mfcListCtrlLog;
  CListCtrl activeJobsList;
  std::vector<ScheduleRunner::ActiveJob> activeJobs;
  HICON stopJobIcon = NULL;

  CTabCtrl	m_mfcTabCtrl;
  //}}AFX_DATA

  // ClassWizard generated virtual function overrides
  //{{AFX_VIRTUAL(CBackUpDlg)
public:
  virtual BOOL PreTranslateMessage( MSG* pMsg );
protected:
  virtual void DoDataExchange( CDataExchange* pDX );	// DDX/DDV support
  //}}AFX_VIRTUAL

public:
  virtual void TrayRightClick();

  // ScheduleRunnerHost
  void OnScheduleRemoving( Schedule* schedulePtr ) override;
  void ShowUserMessage( LPCWSTR text ) override;
  void OnJobsChanged() override;
  std::future<void> SaveBeforePowerAction() override;

  // Implementation
protected:

  BOOL m_boolAccessMessages;

  void ChangeTab( const int l_intSelected );
  void ChangeListSelection();
  void RefreshActiveJobs();
  void ResizeActiveJobsColumns();
  void StopActiveJob( int row );
  void UpdateActiveJobsGrid();
  afx_msg LRESULT OnJobHostRequest( WPARAM, LPARAM );
  afx_msg LRESULT OnActiveJobsChanged( WPARAM, LPARAM );
  afx_msg void OnDrawActiveJob( NMHDR* header, LRESULT* result );
  afx_msg void OnClickActiveJob( NMHDR* header, LRESULT* result );
  void ReCalculateLayout();
  BOOL OnExitDialog();
  CEListCtrl* GetCurrentListCtrl();

  CEUpdaterService m_ceUpdaterService;

protected:

  DWORD m_dwordSelectedListCtrl;

  UINT_PTR m_intTimer;
  std::mutex jobHostMutex;
  std::deque<CString> pendingUserMessages;
  std::deque<std::promise<void>> pendingPowerSaves;
  bool showingJobMessage = false;
  BOOL m_boolAllowTimer;
  BOOL m_boolTrayIconType;

  // Generated message map functions
  //{{AFX_MSG(CBackUpDlg)
  virtual BOOL OnInitDialog();
  //	afx_msg BOOL OnEraseBkgnd(CDC* pDC);
  afx_msg LRESULT OnDeviceChange( WPARAM wParam, LPARAM lParam );
  afx_msg void OnPaint();
  afx_msg void OnButtonNew();
  afx_msg void OnButtonAbout();
  afx_msg void OnSelectChangeTab( NMHDR* pNMHDR, LRESULT* pResult );
  afx_msg void OnButtonEdit();
  afx_msg void OnTimer( UINT_PTR nIDEvent );
  afx_msg void OnDblClickList( NMHDR* pNMHDR, LRESULT* pResult );
  afx_msg void OnChangedListItem( NMHDR* pNMHDR, LRESULT* pResult );
  afx_msg void OnButtonDelete();
  afx_msg void OnButtonRunnow();
  afx_msg void OnButtonSetting();
  afx_msg void OnButtonHelp();
  virtual void OnOK();
  virtual void OnCancel();
  afx_msg BOOL OnQueryEndSession();
  afx_msg void OnRclickList( NMHDR* pNMHDR, LRESULT* pResult );
  //}}AFX_MSG
  DECLARE_MESSAGE_MAP()
};
