// Document modified at : Thursday, January 09, 2003 12:12:34 AM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "CButtonST.h"
#include "CEAdvButton.h"
#include "action_dialog.h"
#include "action_power.h"

class ActionPowerDialog : public ActionDialog {
  // Construction

 public:

  ActionPowerDialog(ActionPowerPointer action, CWnd* parent_window = NULL);  // standard constructor

  // Dialog Data
  //{{AFX_DATA(ActionPowerDialog)
  enum { IDD = IDD_19_ACTION_POWER };

  CButtonST button_help19_;
  CEAdvButton button_hibernate_;
  CButton button_force_;
  CComboBox combo_ctrl_;
  //}}AFX_DATA


  // Overrides
  // ClassWizard generated virtual function overrides
  //{{AFX_VIRTUAL(ActionPowerDialog)

 protected:

  void DoDataExchange(CDataExchange* data_exchange) override;  // DDX/DDV support
                                                               //}}AFX_VIRTUAL

  // Implementation

 protected:

  ActionPowerPointer action_;
  virtual BOOL HibernationAvailable() const;

  // Generated message map functions
  //{{AFX_MSG(ActionPowerDialog)
  BOOL OnInitDialog() override;
  afx_msg void OnButtonHelp() override;
  void OnOK() override;
  //}}AFX_MSG
  DECLARE_MESSAGE_MAP()
};
