// Document modified at : Sunday, May 25, 2003 02:35:10 PM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "CEAdvButton.h"
#include "CECheckStatic.h"
#include "CEListCtrl.h"
#include "CEResizeDialog.h"
#include "resource.h"

class ScheduleDialog : public CEResizeDialog {
  // Construction

 public:

  ScheduleDialog(LPSCHEDULE lp_ceSchedule, CWnd* pParent = NULL);  // standard constructor

  // Dialog Data
  //{{AFX_DATA(CEScheduleDlg)
  enum { IDD = IDD_07_SCHEDULE };

  CButtonST m_ctrlButtonHelp07;
  CEListCtrl m_ctrlListEvents;
  CEListCtrl m_ctrlListActions;
  CString m_csAlias;
  CString m_csDescription;
  BOOL m_boolActive;
  BOOL m_boolDeleteAfterEvent;
  //}}AFX_DATA

  LPSCHEDULE mp_ceSchedule;

  CString m_csOldAlias;

  // Overrides
  // ClassWizard generated virtual function overrides
  //{{AFX_VIRTUAL(CEScheduleDlg)

 protected:

  virtual void DoDataExchange(CDataExchange* pDX);  // DDX/DDV support
                                                    //}}AFX_VIRTUAL

  // Implementation

 protected:

  void ChangeTasksSelection();
  void ChangeActionsSelection();
  void ReCalculateLayout();

  // Generated message map functions
  //{{AFX_MSG(CEScheduleDlg)
  virtual BOOL OnInitDialog();
  virtual void OnOK();
  virtual void OnCancel();
  afx_msg void ActionAdd();
  afx_msg void EventAdd();
  afx_msg void ActionDelete();
  afx_msg void ActionSetup();
  afx_msg void ActionMove();
  afx_msg void EventDelete();
  afx_msg void DblClickListActions(NMHDR* pNMHDR, LRESULT* pResult);
  afx_msg void DblClickListEvents(NMHDR* pNMHDR, LRESULT* pResult);
  afx_msg void EventSetup();
  afx_msg void OnButtonHelp();
  afx_msg void OnCheckActive();
  afx_msg void OnItemChangedActions(NMHDR* pNMHDR, LRESULT* pResult);
  afx_msg void OnItemChangedTasks(NMHDR* pNMHDR, LRESULT* pResult);
  afx_msg void OnRclickListActions(NMHDR* pNMHDR, LRESULT* pResult);
  //}}AFX_MSG
  DECLARE_MESSAGE_MAP()
};
