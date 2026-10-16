// Document modified at : Sunday, December 01, 2002 01:38:53 AM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "CEResizeDialog.h"
#include "folder_dynamic.h"
#include "resource.h"

class FolderDynamicDialog : public CEResizeDialog {
  // Construction

 public:

  FolderDynamicDialog(FolderDynamicPointer folder, CWnd* parent_window = NULL);  // standard constructor

  // Dialog Data
  //{{AFX_DATA(CEFolderDynamicDlg)
  enum { IDD = IDD_0D_DYNAMIC_FOLDER };

  CButtonST button_help0_d_;
  CString configuration_;
  CString description_;
  //}}AFX_DATA


  // Overrides
  // ClassWizard generated virtual function overrides
  //{{AFX_VIRTUAL(CEFolderDynamicDlg)

 protected:

  void DoDataExchange(CDataExchange* data_exchange) override;  // DDX/DDV support
                                                               //}}AFX_VIRTUAL

  // Implementation

 protected:

  FolderDynamicPointer folder_;
  void ReCalculateLayout() override;
  void ShowPreview();

  // Generated message map functions
  //{{AFX_MSG(CEFolderDynamicDlg)
  BOOL OnInitDialog() override;
  afx_msg void OnButtonHelp() override;
  void OnOK() override;
  void OnCancel() override;
  virtual afx_msg void OnButtonBrowse();
  afx_msg void ConfigurationChanged();
  //}}AFX_MSG
  DECLARE_MESSAGE_MAP()
};
