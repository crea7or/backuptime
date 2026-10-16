// Document modified at : Saturday, March 20, 2010 8:49:39 PM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

// #include "CEDialog.h"
// #include "CERichEditInbox.h"

class CEUpdaterDlg : public CDialog {
  // Construction

 public:

  CEUpdaterDlg(CWnd* pParent = NULL);  // standard constructor

  // Dialog Data
  //{{AFX_DATA(CEUpdaterDlg)
  enum { IDD = IDD_3F_UPDATER };

  CButtonST m_ctrlButtonHelp;
  CButtonST m_ctrlButtonBrowse;
  CString m_csPath;
  CERichEditCtrl m_ctrlRichEditMessage;
  BOOL checkForUpdates;
  //}}AFX_DATA


  // Overrides
  // ClassWizard generated virtual function overrides
  //{{AFX_VIRTUAL(CEUpdaterDlg)

 protected:

  virtual void DoDataExchange(CDataExchange* pDX);  // DDX/DDV support
                                                    //}}AFX_VIRTUAL

 public:

  void SetMessage(LPBYTE lp_byteMessage, DWORD l_dwordMessageSize) {
    mp_byteMessage = lp_byteMessage;
    m_dwordMessageSize = l_dwordMessageSize;
  };

  // Implementation

 protected:

  CString m_csFileName;
  LPBYTE mp_byteMessage;
  DWORD m_dwordMessageSize;
  virtual void ExplainDownload();

  // Generated message map functions
  //{{AFX_MSG(CEUpdaterDlg)
  virtual BOOL OnInitDialog();
  virtual void OnCancel();
  afx_msg void OnButtonHelp();
  afx_msg void OnButtonBrowse();
  virtual void OnOK();
  //}}AFX_MSG
  DECLARE_MESSAGE_MAP()
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.
