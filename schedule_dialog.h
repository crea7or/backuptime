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

  ScheduleDialog(SchedulePointer schedule, CWnd* parent_window = NULL);  // standard constructor

  // Dialog Data
  //{{AFX_DATA(CEScheduleDlg)
  enum { IDD = IDD_07_SCHEDULE };

  CButtonST button_help07_;
  CEListCtrl list_events_;
  CEListCtrl list_actions_;
  CString alias_;
  CString description_;
  BOOL active_;
  BOOL delete_after_event_;
  //}}AFX_DATA

  SchedulePointer schedule_;

  CString old_alias_;

  // Overrides
  // ClassWizard generated virtual function overrides
  //{{AFX_VIRTUAL(CEScheduleDlg)

 protected:

  void DoDataExchange(CDataExchange* data_exchange) override;  // DDX/DDV support
                                                               //}}AFX_VIRTUAL

  // Implementation

 protected:

  void ChangeTasksSelection();
  void ChangeActionsSelection();
  void ReCalculateLayout() override;

  // Generated message map functions
  //{{AFX_MSG(CEScheduleDlg)
  BOOL OnInitDialog() override;
  void OnOK() override;
  void OnCancel() override;
  afx_msg void ActionAdd();
  afx_msg void EventAdd();
  afx_msg void ActionDelete();
  afx_msg void ActionSetup();
  afx_msg void ActionMove();
  afx_msg void EventDelete();
  afx_msg void DblClickListActions(NMHDR* notification, LRESULT* result);
  afx_msg void DblClickListEvents(NMHDR* notification, LRESULT* result);
  afx_msg void EventSetup();
  afx_msg void OnButtonHelp() override;
  afx_msg void OnCheckActive();
  afx_msg void OnItemChangedActions(NMHDR* notification, LRESULT* result);
  afx_msg void OnItemChangedTasks(NMHDR* notification, LRESULT* result);
  afx_msg void OnRclickListActions(NMHDR* notification, LRESULT* result);
  //}}AFX_MSG
  DECLARE_MESSAGE_MAP()
};
