// Document modified at : Friday, August 02, 2002 11:47:52 PM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "CEDialog.h"
#include "name_filter.h"
#include "resource.h"

class FilterDialog : public CEDialog {
  // Construction

 public:

  FilterDialog(FilterPointer filter, CWnd* parent_window = NULL);  // standard constructor

  // Dialog Data
  //{{AFX_DATA(CEFilterDlg)
  enum { IDD = IDD_0A_FILTER };

  CButtonST button_help0_a_;
  CString mask_;
  //}}AFX_DATA

  FilterPointer filter_;

  // Overrides
  // ClassWizard generated virtual function overrides
  //{{AFX_VIRTUAL(CEFilterDlg)

 protected:

  void DoDataExchange(CDataExchange* data_exchange) override;  // DDX/DDV support
                                                               //}}AFX_VIRTUAL

  // Implementation

 protected:

  // Generated message map functions
  //{{AFX_MSG(CEFilterDlg)
  void OnOK() override;
  void OnCancel() override;
  BOOL OnInitDialog() override;
  afx_msg void OnButtonHelp() override;
  //}}AFX_MSG
  DECLARE_MESSAGE_MAP()
};
