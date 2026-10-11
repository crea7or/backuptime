// Document modified at : Saturday, August 03, 2002 12:53:02 AM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "action_dialog.h"
#include "action_execute.h"

class ActionExecuteDialog : public ActionDialog {
  // Construction

 public:

  ActionExecuteDialog(LPACTIONEXECUTE lp_ceAction, CWnd* pParent = NULL);  // standard constructor

  // Dialog Data
  //{{AFX_DATA(ActionExecuteDialog)
  enum { IDD = IDD_14_ACTION_EXECUTE };

  CButtonST m_ctrlButtonHelp14;
  CString m_csArguments;
  //}}AFX_DATA


  // Overrides
  // ClassWizard generated virtual function overrides
  //{{AFX_VIRTUAL(ActionExecuteDialog)

 protected:

  virtual void DoDataExchange(CDataExchange* pDX);  // DDX/DDV support
                                                    //}}AFX_VIRTUAL

  // Implementation

 protected:

  LPACTIONEXECUTE mp_ceAction;

  // Generated message map functions
  //{{AFX_MSG(ActionExecuteDialog)
  virtual void OnOK();
  afx_msg void Browse();
  virtual BOOL OnInitDialog();
  afx_msg void OnButtonHelp();
  //}}AFX_MSG
  DECLARE_MESSAGE_MAP()
};
