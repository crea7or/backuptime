// Document modified at : Friday, August 02, 2002 11:50:33 PM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "CEActionDialog.h"
#include "CEActionPlaySound.h"

class CEActionPlaySoundDlg : public CEActionDialog
{
  // Construction
public:
  CEActionPlaySoundDlg( LPACTIONPLAYSOUND lp_ceAction, CWnd* pParent = NULL );   // standard constructor

// Dialog Data
  //{{AFX_DATA(CEActionPlaySoundDlg)
  enum
  {
    IDD = IDD_12_ACTION_PLAYSOUND
  };
  CButtonST	m_ctrlButtonHelp12;
  //}}AFX_DATA


// Overrides
  // ClassWizard generated virtual function overrides
  //{{AFX_VIRTUAL(CEActionPlaySoundDlg)
protected:
  virtual void DoDataExchange( CDataExchange* pDX );    // DDX/DDV support
  //}}AFX_VIRTUAL

// Implementation
protected:

  LPACTIONPLAYSOUND mp_ceAction;

  // Generated message map functions
  //{{AFX_MSG(CEActionPlaySoundDlg)
  afx_msg void OnBrowse();
  virtual void OnOK();
  virtual BOOL OnInitDialog();
  afx_msg void OnButtonHelp();
  //}}AFX_MSG
  DECLARE_MESSAGE_MAP()
};
