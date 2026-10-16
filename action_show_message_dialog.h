// Document modified at : Friday, August 02, 2002 11:49:06 PM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "action_dialog.h"
#include "action_show_message.h"

class ActionShowMessageDialog : public ActionDialog {
  // Construction

 public:

  ActionShowMessageDialog(ActionShowMessagePointer action, CWnd* parent_window = NULL);  // standard constructor

  // Dialog Data
  //{{AFX_DATA( ActionShowMessageDialog )
  enum { IDD = IDD_11_ACTION_SHOWMESSAGE };

  CButtonST button_help11_;
  //}}AFX_DATA


  // Overrides
  // ClassWizard generated virtual function overrides
  //{{AFX_VIRTUAL( ActionShowMessageDialog )

 protected:

  void DoDataExchange(CDataExchange* data_exchange) override;  // DDX/DDV support
                                                               //}}AFX_VIRTUAL

  // Implementation

 protected:

  ActionShowMessagePointer action_;

  // Generated message map functions
  //{{AFX_MSG( ActionShowMessageDialog )
  void OnOK() override;
  BOOL OnInitDialog() override;
  afx_msg void OnButtonHelp() override;
  //}}AFX_MSG
  DECLARE_MESSAGE_MAP()
};
