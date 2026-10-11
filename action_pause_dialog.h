// Document modified at : Thursday, August 29, 2002 03:23:36 PM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "action_dialog.h"
#include "action_pause.h"

class ActionPauseDialog : public ActionDialog {
  // Construction

 public:

  ActionPauseDialog(LPACTIONPAUSE lp_ceAction, CWnd* pParent = NULL);  // standard constructor

  // Dialog Data
  //{{AFX_DATA(ActionPauseDialog)
  enum { IDD = IDD_17_ACTION_PAUSE };

  CButtonST m_ctrlButtonHelp17;
  DWORD m_dwordMilliseconds;
  //}}AFX_DATA


  // Overrides
  // ClassWizard generated virtual function overrides
  //{{AFX_VIRTUAL(ActionPauseDialog)

 protected:

  virtual void DoDataExchange(CDataExchange* pDX);  // DDX/DDV support
                                                    //}}AFX_VIRTUAL

  // Implementation

 protected:

  LPACTIONPAUSE mp_ceAction;


  // Generated message map functions
  //{{AFX_MSG(ActionPauseDialog)
  virtual void OnOK();
  virtual BOOL OnInitDialog();
  afx_msg void OnButtonHelp();
  //}}AFX_MSG
  DECLARE_MESSAGE_MAP()
};
