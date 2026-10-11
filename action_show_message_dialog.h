// Document modified at : Friday, August 02, 2002 11:49:06 PM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "action_dialog.h"
#include "action_show_message.h"

class ActionShowMessageDialog : public ActionDialog {
  // Construction

 public:

  ActionShowMessageDialog(LPACTIONSHOWMESSAGE lp_ceAction, CWnd* pParent = NULL);  // standard constructor

  // Dialog Data
  //{{AFX_DATA( ActionShowMessageDialog )
  enum { IDD = IDD_11_ACTION_SHOWMESSAGE };

  CButtonST m_ctrlButtonHelp11;
  //}}AFX_DATA


  // Overrides
  // ClassWizard generated virtual function overrides
  //{{AFX_VIRTUAL( ActionShowMessageDialog )

 protected:

  virtual void DoDataExchange(CDataExchange* pDX);  // DDX/DDV support
                                                    //}}AFX_VIRTUAL

  // Implementation

 protected:

  LPACTIONSHOWMESSAGE mp_ceAction;

  // Generated message map functions
  //{{AFX_MSG( ActionShowMessageDialog )
  virtual void OnOK();
  virtual BOOL OnInitDialog();
  afx_msg void OnButtonHelp();
  //}}AFX_MSG
  DECLARE_MESSAGE_MAP()
};
