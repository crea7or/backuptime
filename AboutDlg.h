// Document modified at : Thursday, August 08, 2002 04:22:57 AM , by user : Pavel Sokolov , from computer : CREA7OR
// AboutDlg.h : header file
#pragma once

#include "CEDialog.h"
#include "CHyperLink.h"

class CAboutDlg : public CEDialog {
 public:

  CAboutDlg();

  CHyperLink m_ctrlWebPage;
  CHyperLink m_ctrlPurchasePage;
  CHyperLink m_ctrlSupportEmail;
  CHyperLink m_ctrlInfoPage;

  // Dialog Data
  //{{AFX_DATA(CAboutDlg)
  enum { IDD = IDD_04_ABOUTBOX };

  CButtonST m_ctrlButtonHelp04;
  //}}AFX_DATA

  // ClassWizard generated virtual function overrides
  //{{AFX_VIRTUAL(CAboutDlg)

 protected:

  virtual void DoDataExchange(CDataExchange* pDX);  // DDX/DDV support
                                                    //}}AFX_VIRTUAL

  // Implementation

 protected:

  //{{AFX_MSG(CAboutDlg)
  virtual BOOL OnInitDialog();
  afx_msg void OnButtonHelp();
  //}}AFX_MSG
  DECLARE_MESSAGE_MAP()
};
