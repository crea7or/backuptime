// Document modified at : Saturday, March 20, 2010 8:49:39 PM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

// #include "CEDialog.h"
// #include "CERichEditInbox.h"

class CEUpdaterDlg : public CDialog {
  // Construction

 public:

  CEUpdaterDlg(CWnd* parent_window = NULL);  // standard constructor

  // Dialog Data
  //{{AFX_DATA(CEUpdaterDlg)
  enum { IDD = IDD_3F_UPDATER };

  CButtonST help_button_;
  CButtonST button_browse_;
  CString path_;
  CERichEditCtrl rich_edit_message_;
  BOOL check_for_updates_;
  //}}AFX_DATA


  // Overrides
  // ClassWizard generated virtual function overrides
  //{{AFX_VIRTUAL(CEUpdaterDlg)

 protected:

  void DoDataExchange(CDataExchange* data_exchange) override;  // DDX/DDV support
                                                               //}}AFX_VIRTUAL

 public:

  void SetMessage(LPBYTE message, DWORD message_size) {
    message_ = message;
    message_size_ = message_size;
  };

  // Implementation

 protected:

  CString file_name_;
  LPBYTE message_;
  DWORD message_size_;
  virtual void ExplainDownload();

  // Generated message map functions
  //{{AFX_MSG(CEUpdaterDlg)
  BOOL OnInitDialog() override;
  void OnCancel() override;
  afx_msg void OnButtonHelp();
  afx_msg void OnButtonBrowse();
  void OnOK() override;
  //}}AFX_MSG
  DECLARE_MESSAGE_MAP()
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.
