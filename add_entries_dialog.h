// Document modified at : Sunday, May 16, 2010 4:08:46 AM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "CEResizeDialog.h"
#include "abstract_container.h"
#include "entry.h"

class AddEntriesDialog : public CEResizeDialog {
  // Construction

 public:

  AddEntriesDialog(LPABSTRACTCONTAINER lp_ceSource, LPABSTRACTCONTAINER lp_ceDestination, CWnd* pParent = NULL);  // standard constructor

  // Dialog Data
  //{{AFX_DATA(CEAddEntrysDlg)
  enum { IDD = IDD_08_ADD_ENTRIES };

  CButtonST m_ctrlButtonHelp08;
  CEListCtrl m_mfcListCtrl;
  //}}AFX_DATA


  // Overrides
  // ClassWizard generated virtual function overrides
  //{{AFX_VIRTUAL(CEAddEntrysDlg)

 protected:

  virtual void DoDataExchange(CDataExchange* pDX);  // DDX/DDV support
                                                    //}}AFX_VIRTUAL

 public:

  LPENTRY GetAddedAction() {
    return mp_ceAddedAction;
  }

  // Implementation

 protected:

  virtual void ReCalculateLayout();

  BOOL CopyItem(int l_intItem);
  int m_intAdded;
  int m_intDublicated;
  LPENTRY mp_ceAddedAction;

  LPABSTRACTCONTAINER mp_ceSource;
  LPABSTRACTCONTAINER mp_ceDestination;

  // Generated message map functions
  //{{AFX_MSG(CEAddEntrysDlg)
  virtual void OnOK();
  virtual BOOL OnInitDialog();
  afx_msg void NewEntry();
  afx_msg void OnDblClickList(NMHDR* pNMHDR, LRESULT* pResult);
  afx_msg void OnButtonHelp();
  //}}AFX_MSG
  DECLARE_MESSAGE_MAP()
};
