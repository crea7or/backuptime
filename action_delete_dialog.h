// Document modified at : Sunday, December 01, 2002 10:01:03 PM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "action_delete.h"
#include "action_dialog.h"

class ActionDeleteDialog : public ActionDialog {
  // Construction

 public:

  ActionDeleteDialog(ActionDeletePointer action, CWnd* parent_window = NULL);  // standard constructor

  // Dialog Data
  //{{AFX_DATA(ActionDeleteDialog)
  enum { IDD = IDD_18_ACTION_DELETE };

  CEListCtrl list_source_;
  CButtonST button_help18_;
  BOOL delete_folders_;
  BOOL delete_read_only_;
  //}}AFX_DATA


  // Overrides
  // ClassWizard generated virtual function overrides
  //{{AFX_VIRTUAL(ActionDeleteDialog)

 protected:

  void DoDataExchange(CDataExchange* data_exchange) override;  // DDX/DDV support
                                                               //}}AFX_VIRTUAL

  // Implementation

 protected:

  ActionDeletePointer action_;
  void ChangeSourceSelection();
  void ReCalculateLayout() override;


  // Generated message map functions
  //{{AFX_MSG(ActionDeleteDialog)
  void OnOK() override;
  BOOL OnInitDialog() override;
  afx_msg void OnButtonHelp() override;
  afx_msg void OnDblclkListSource(NMHDR* notification, LRESULT* result);
  afx_msg void OnSourceAdd();
  afx_msg void OnSourceEdit();
  afx_msg void OnSourceDelete();
  afx_msg void OnItemchangedListSource(NMHDR* notification, LRESULT* result);
  afx_msg void OnRclickListSource(NMHDR* notification, LRESULT* result);
  afx_msg void OnAddSourceCustom();
  //}}AFX_MSG
  DECLARE_MESSAGE_MAP()
};
