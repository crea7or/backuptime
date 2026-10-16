// Document modified at : Friday, August 02, 2002 11:47:52 PM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "CEDialog.h"
#include "name_filter.h"
#include "resource.h"

class FilterDialog : public CEDialog {
  // Construction

 public:

  FilterDialog(LPFILTER lp_ceFilter, CWnd* pParent = NULL);  // standard constructor

  // Dialog Data
  //{{AFX_DATA(CEFilterDlg)
  enum { IDD = IDD_0A_FILTER };

  CButtonST m_ctrlButtonHelp0A;
  CString m_csMask;
  //}}AFX_DATA

  LPFILTER mp_ceFilter;

  // Overrides
  // ClassWizard generated virtual function overrides
  //{{AFX_VIRTUAL(CEFilterDlg)

 protected:

  virtual void DoDataExchange(CDataExchange* pDX);  // DDX/DDV support
                                                    //}}AFX_VIRTUAL

  // Implementation

 protected:

  // Generated message map functions
  //{{AFX_MSG(CEFilterDlg)
  virtual void OnOK();
  virtual void OnCancel();
  virtual BOOL OnInitDialog();
  afx_msg void OnButtonHelp();
  //}}AFX_MSG
  DECLARE_MESSAGE_MAP()
};
