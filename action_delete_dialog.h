// Document modified at : Sunday, December 01, 2002 10:01:03 PM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "action_delete.h"
#include "action_dialog.h"

class ActionDeleteDialog : public ActionDialog {
  // Construction

 public:

  ActionDeleteDialog(LPACTIONDELETE lp_ceAction, CWnd* pParent = NULL);  // standard constructor

  // Dialog Data
  //{{AFX_DATA(ActionDeleteDialog)
  enum { IDD = IDD_18_ACTION_DELETE };

  CEListCtrl m_ctrlListSource;
  CButtonST m_ctrlButtonHelp18;
  BOOL m_boolDeleteFolders;
  BOOL m_boolDeleteReadOnly;
  //}}AFX_DATA


  // Overrides
  // ClassWizard generated virtual function overrides
  //{{AFX_VIRTUAL(ActionDeleteDialog)

 protected:

  virtual void DoDataExchange(CDataExchange* pDX);  // DDX/DDV support
                                                    //}}AFX_VIRTUAL

  // Implementation

 protected:

  LPACTIONDELETE mp_ceAction;
  void ChangeSourceSelection();
  void ReCalculateLayout();


  // Generated message map functions
  //{{AFX_MSG(ActionDeleteDialog)
  virtual void OnOK();
  virtual BOOL OnInitDialog();
  afx_msg void OnButtonHelp();
  afx_msg void OnDblclkListSource(NMHDR* pNMHDR, LRESULT* pResult);
  afx_msg void OnSourceAdd();
  afx_msg void OnSourceEdit();
  afx_msg void OnSourceDelete();
  afx_msg void OnItemchangedListSource(NMHDR* pNMHDR, LRESULT* pResult);
  afx_msg void OnRclickListSource(NMHDR* pNMHDR, LRESULT* pResult);
  afx_msg void OnAddSourceCustom();
  //}}AFX_MSG
  DECLARE_MESSAGE_MAP()
};
