// Document modified at : Thursday, January 09, 2003 12:12:34 AM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "CButtonST.h"
#include "CEAdvButton.h"
#include "action_dialog.h"
#include "action_power.h"

class ActionPowerDialog : public ActionDialog {
  // Construction

 public:

  ActionPowerDialog(LPACTIONPOWER lp_ceAction, CWnd* pParent = NULL);  // standard constructor

  // Dialog Data
  //{{AFX_DATA(ActionPowerDialog)
  enum { IDD = IDD_19_ACTION_POWER };

  CButtonST m_ctrlButtonHelp19;
  CEAdvButton m_ctrlButtonHibernate;
  CButton m_ctrlButtonForce;
  CComboBox m_mfcComboCtrl;
  //}}AFX_DATA


  // Overrides
  // ClassWizard generated virtual function overrides
  //{{AFX_VIRTUAL(ActionPowerDialog)

 protected:

  virtual void DoDataExchange(CDataExchange* pDX);  // DDX/DDV support
                                                    //}}AFX_VIRTUAL

  // Implementation

 protected:

  LPACTIONPOWER mp_ceAction;
  virtual BOOL HibernationAvailable() const;

  // Generated message map functions
  //{{AFX_MSG(ActionPowerDialog)
  virtual BOOL OnInitDialog();
  afx_msg void OnButtonHelp();
  virtual void OnOK();
  //}}AFX_MSG
  DECLARE_MESSAGE_MAP()
};
