// Document modified at : Thursday, January 09, 2003 12:12:34 AM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "CEActionDialog.h"
#include "CEActionPower.h"
#include "CEAdvButton.h"
#include "CButtonST.h"

class CEActionPowerDlg : public CEActionDialog
{
  // Construction
public:
  CEActionPowerDlg( LPACTIONPOWER lp_ceAction, CWnd* pParent = NULL );   // standard constructor

// Dialog Data
  //{{AFX_DATA(CEActionPowerDlg)
  enum
  {
    IDD = IDD_19_ACTION_POWER
  };
  CButtonST	m_ctrlButtonHelp19;
  CEAdvButton	m_ctrlButtonHibernate;
  CButton	m_ctrlButtonForce;
  CComboBox	m_mfcComboCtrl;
  //}}AFX_DATA


// Overrides
  // ClassWizard generated virtual function overrides
  //{{AFX_VIRTUAL(CEActionPowerDlg)
protected:
  virtual void DoDataExchange( CDataExchange* pDX );    // DDX/DDV support
  //}}AFX_VIRTUAL

// Implementation
protected:

  LPACTIONPOWER mp_ceAction;

  // Generated message map functions
  //{{AFX_MSG(CEActionPowerDlg)
  virtual BOOL OnInitDialog();
  afx_msg void OnButtonHelp();
  virtual void OnOK();
  //}}AFX_MSG
  DECLARE_MESSAGE_MAP()
};
