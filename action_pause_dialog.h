// Document modified at : Thursday, August 29, 2002 03:23:36 PM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "action_dialog.h"
#include "action_pause.h"

class ActionPauseDialog : public ActionDialog {
  // Construction

 public:

  ActionPauseDialog(ActionPausePointer action, CWnd* parent_window = NULL);  // standard constructor

  // Dialog Data
  //{{AFX_DATA(ActionPauseDialog)
  enum { IDD = IDD_17_ACTION_PAUSE };

  CButtonST button_help17_;
  DWORD milliseconds_;
  //}}AFX_DATA


  // Overrides
  // ClassWizard generated virtual function overrides
  //{{AFX_VIRTUAL(ActionPauseDialog)

 protected:

  void DoDataExchange(CDataExchange* data_exchange) override;  // DDX/DDV support
                                                               //}}AFX_VIRTUAL

  // Implementation

 protected:

  ActionPausePointer action_;


  // Generated message map functions
  //{{AFX_MSG(ActionPauseDialog)
  void OnOK() override;
  BOOL OnInitDialog() override;
  afx_msg void OnButtonHelp() override;
  //}}AFX_MSG
  DECLARE_MESSAGE_MAP()
};
