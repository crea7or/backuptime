// Document modified at : Friday, July 26, 2002 11:51:00 PM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

class CEHelpDlg : public CEDialog {
  // Construction

 public:

  CEHelpDlg(CWnd* pParent = NULL);  // standard constructor

  // Dialog Data
  //{{AFX_DATA( CEHelpDlg )
  enum { IDD = IDD_DIALOG_HELP };

  CButtonST m_ctrlButtonClose;
  //}}AFX_DATA


  // Overrides
  // ClassWizard generated virtual function overrides
  //{{AFX_VIRTUAL( CEHelpDlg )

 protected:

  virtual void DoDataExchange(CDataExchange* pDX);  // DDX/DDV support
                                                    //}}AFX_VIRTUAL

  // Implementation

 protected:

  // Generated message map functions
  //{{AFX_MSG( CEHelpDlg )
  virtual void OnOK();
  virtual BOOL OnInitDialog();
  virtual void OnCancel();
  //}}AFX_MSG
  DECLARE_MESSAGE_MAP()
};
