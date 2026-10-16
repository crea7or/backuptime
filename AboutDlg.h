// Document modified at : Thursday, August 08, 2002 04:22:57 AM , by user : Pavel Sokolov , from computer : CREA7OR
// AboutDlg.h : header file
#pragma once

#include "CEDialog.h"
#include "CHyperLink.h"

class CAboutDlg : public CEDialog {
 public:

  CAboutDlg();

  CHyperLink web_page_;
  CHyperLink purchase_page_;
  CHyperLink support_email_;
  CHyperLink info_page_;

  // Dialog Data
  //{{AFX_DATA(CAboutDlg)
  enum { IDD = IDD_04_ABOUTBOX };

  CButtonST help_button_;
  //}}AFX_DATA

  // ClassWizard generated virtual function overrides
  //{{AFX_VIRTUAL(CAboutDlg)

 protected:

  void DoDataExchange(CDataExchange* data_exchange) override;  // DDX/DDV support
                                                               //}}AFX_VIRTUAL

  // Implementation

 protected:

  //{{AFX_MSG(CAboutDlg)
  BOOL OnInitDialog() override;
  afx_msg void OnButtonHelp() override;
  //}}AFX_MSG
  DECLARE_MESSAGE_MAP()
};
