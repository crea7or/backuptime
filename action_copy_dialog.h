// Document modified at : Thursday, April 20, 2017 3:50:08 AM , by user : Pavel , from computer : CREA7OR
#pragma once

#include "action_copy.h"
#include "action_dialog.h"

class ActionCopyDialog : public ActionDialog {
  // Construction

 public:

  ActionCopyDialog(LPACTIONCOPY lp_ceAction, CWnd* pParent = NULL);  // standard constructor

  // Dialog Data
  //{{AFX_DATA( ActionCopyDialog )
  enum { IDD = IDD_10_ACTION_COPY };

  CEAdvButton m_ctrlOnlyNewButton;
  CComboBox m_ctrlComboBoxFullType;
  CButtonST m_ctrlButtonHelp10;
  CEListCtrl m_ctrlListSource;
  CEListCtrl m_ctrlListDestination;
  BOOL m_boolOnlyNewModified;
  BOOL verify_;
  BOOL allow_decrypted_;
  DWORD m_dwordFullEveryValue;
  //}}AFX_DATA


  // Overrides
  // ClassWizard generated virtual function overrides
  //{{AFX_VIRTUAL( ActionCopyDialog )

 protected:

  virtual void DoDataExchange(CDataExchange* pDX);  // DDX/DDV support
                                                    //}}AFX_VIRTUAL

  // Implementation

 protected:

  LPACTIONCOPY mp_ceAction;
  void ChangeDestinationSelection();
  void ChangeSourceSelection();
  void ReCalculateLayout();

  // Generated message map functions
  //{{AFX_MSG( ActionCopyDialog )
  virtual BOOL OnInitDialog();
  afx_msg void DestinationAdd();
  afx_msg void SourceAdd();
  afx_msg void SourceFolderEdit();
  virtual void OnOK();
  afx_msg void DblClickListSource(NMHDR* pNMHDR, LRESULT* pResult);
  afx_msg void DblClickListDestination(NMHDR* pNMHDR, LRESULT* pResult);
  afx_msg void SourceDelete();
  afx_msg void DestinationDelete();
  afx_msg void OnButtonHelp();
  afx_msg void DestinationAddDynamic();
  afx_msg void DestinationEdit();
  afx_msg void OnChangeDestination(NMHDR* pNMHDR, LRESULT* pResult);
  afx_msg void OnChangeSource(NMHDR* pNMHDR, LRESULT* pResult);
  afx_msg void OnButtonSourceCustom();
  afx_msg void OnRclickListSource(NMHDR* pNMHDR, LRESULT* pResult);
  afx_msg void OnRclickListDestination(NMHDR* pNMHDR, LRESULT* pResult);
  //}}AFX_MSG
  DECLARE_MESSAGE_MAP()
};
