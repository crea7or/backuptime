// Document modified at : Saturday, August 03, 2002 12:53:02 AM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "CEActionExecute.h"
#include "CEActionDialog.h"

class CEActionExecuteDlg : public CEActionDialog
{
  // Construction
public:
  CEActionExecuteDlg( LPACTIONEXECUTE lp_ceAction, CWnd* pParent = NULL );   // standard constructor

// Dialog Data
  //{{AFX_DATA(CEActionExecuteDlg)
  enum
  {
    IDD = IDD_14_ACTION_EXECUTE
  };
  CButtonST	m_ctrlButtonHelp14;
  CString	m_csArguments;
  //}}AFX_DATA


// Overrides
  // ClassWizard generated virtual function overrides
  //{{AFX_VIRTUAL(CEActionExecuteDlg)
protected:
  virtual void DoDataExchange( CDataExchange* pDX );    // DDX/DDV support
  //}}AFX_VIRTUAL

// Implementation
protected:

  LPACTIONEXECUTE mp_ceAction;

  // Generated message map functions
  //{{AFX_MSG(CEActionExecuteDlg)
  virtual void OnOK();
  afx_msg void Browse();
  virtual BOOL OnInitDialog();
  afx_msg void OnButtonHelp();
  //}}AFX_MSG
  DECLARE_MESSAGE_MAP()
};
