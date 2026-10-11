// Document modified at : Sunday, December 01, 2002 01:38:53 AM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "CEResizeDialog.h"
#include "folder_dynamic.h"
#include "resource.h"

class FolderDynamicDialog : public CEResizeDialog {
  // Construction

 public:

  FolderDynamicDialog(LPFOLDERDYNAMIC lp_ceFolder, CWnd* pParent = NULL);  // standard constructor

  // Dialog Data
  //{{AFX_DATA(CEFolderDynamicDlg)
  enum { IDD = IDD_0D_DYNAMIC_FOLDER };

  CButtonST m_ctrlButtonHelp0D;
  CString m_csConfiguration;
  CString m_csDescription;
  //}}AFX_DATA


  // Overrides
  // ClassWizard generated virtual function overrides
  //{{AFX_VIRTUAL(CEFolderDynamicDlg)

 protected:

  virtual void DoDataExchange(CDataExchange* pDX);  // DDX/DDV support
                                                    //}}AFX_VIRTUAL

  // Implementation

 protected:

  LPFOLDERDYNAMIC mp_ceFolder;
  void ReCalculateLayout();
  void ShowPreview();

  // Generated message map functions
  //{{AFX_MSG(CEFolderDynamicDlg)
  virtual BOOL OnInitDialog();
  virtual afx_msg void OnButtonHelp();
  virtual void OnOK();
  virtual void OnCancel();
  virtual afx_msg void OnButtonBrowse();
  afx_msg void ConfigurationChanged();
  //}}AFX_MSG
  DECLARE_MESSAGE_MAP()
};
