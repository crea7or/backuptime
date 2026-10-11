// Document modified at : Thursday, April 20, 2017 3:50:09 AM , by user : Pavel , from computer : CREA7OR
#pragma once

#include "action_7zip.h"
#include "action_dialog.h"

class Action7zipDialog : public ActionDialog {
  // Construction

 public:

  Action7zipDialog(LPACTION7ZIP lp_ceAction, CWnd* pParent = NULL);  // standard constructor

  // Dialog Data
  //{{AFX_DATA(Action7zipDialog)
  enum { IDD = IDD_16_ACTION_7ZIP };

  CButtonST m_ctrlButtonHelp16;
  CEListCtrl m_ctrlListSource;
  CEListCtrl m_ctrlListDestination;
  CEAdvButton m_ctrlOnlyNewButton;
  CComboBox m_ctrlComboBoxFullType;
  BOOL m_boolOnlyNewModified;
  DWORD m_dwordFullEveryValue;
  //}}AFX_DATA


  // Overrides
  // ClassWizard generated virtual function overrides
  //{{AFX_VIRTUAL(Action7zipDialog)

 protected:

  virtual void DoDataExchange(CDataExchange* pDX);  // DDX/DDV support
                                                    //}}AFX_VIRTUAL

  // Implementation

 protected:

  LPACTION7ZIP mp_ceAction;
  void ChangeDestinationSelection();
  void ChangeSourceSelection();
  void ShowPreview();
  void ReCalculateLayout();

  // Generated message map functions
  //{{AFX_MSG(Action7zipDialog)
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
  afx_msg void OnChangeZipName();
  afx_msg void OnChangeDestination(NMHDR* pNMHDR, LRESULT* pResult);
  afx_msg void OnChangeSource(NMHDR* pNMHDR, LRESULT* pResult);
  afx_msg void OnButtonSourceCustom();
  afx_msg void OnRclickListSource(NMHDR* pNMHDR, LRESULT* pResult);
  afx_msg void OnRclickListDestination(NMHDR* pNMHDR, LRESULT* pResult);
  //}}AFX_MSG
  DECLARE_MESSAGE_MAP()
};
