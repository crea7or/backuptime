// Document modified at : Saturday, August 03, 2002 12:53:02 AM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "action_dialog.h"
#include "action_execute.h"

class ActionExecuteDialog : public ActionDialog {
  // Construction

 public:

  ActionExecuteDialog(ActionExecutePointer action, CWnd* parent_window = NULL);  // standard constructor

  // Dialog Data
  //{{AFX_DATA(ActionExecuteDialog)
  enum { IDD = IDD_14_ACTION_EXECUTE };

  CButtonST button_help14_;
  CString arguments_;
  //}}AFX_DATA


  // Overrides
  // ClassWizard generated virtual function overrides
  //{{AFX_VIRTUAL(ActionExecuteDialog)

 protected:

  void DoDataExchange(CDataExchange* data_exchange) override;  // DDX/DDV support
                                                               //}}AFX_VIRTUAL

  // Implementation

 protected:

  ActionExecutePointer action_;

  // Generated message map functions
  //{{AFX_MSG(ActionExecuteDialog)
  void OnOK() override;
  afx_msg void Browse();
  BOOL OnInitDialog() override;
  afx_msg void OnButtonHelp() override;
  //}}AFX_MSG
  DECLARE_MESSAGE_MAP()
};
