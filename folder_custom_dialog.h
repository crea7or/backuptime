// Document modified at : Sunday, December 01, 2002 01:27:55 AM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "CEAdvButton.h"
#include "CEResizeDialog.h"
#include "folder_custom.h"
#include "resource.h"

class FolderCustomDialog : public CEResizeDialog {
  // Construction

 public:

  FolderCustomDialog(FolderCustomPointer folder, CWnd* parent_window = NULL);  // standard constructor

  // Dialog Data
  //{{AFX_DATA(FolderCustomDialog)
  enum { IDD = IDD_0F_CUSTOM_FOLDER };

  CButtonST button_help0_f_;
  CComboBox combo_hkey_;
  CString description_;
  CString environment_config_;
  CString event_config_;
  CString registry_path_;
  //}}AFX_DATA


  // Overrides
  // ClassWizard generated virtual function overrides
  //{{AFX_VIRTUAL(FolderCustomDialog)

 protected:

  void DoDataExchange(CDataExchange* data_exchange) override;  // DDX/DDV support
                                                               //}}AFX_VIRTUAL

  // Implementation

 protected:

  void EnableControl(UINT control_id, BOOL enable);
  void ReCalculateLayout() override;
  FolderCustomPointer folder_;
  CustomFolderType custom_type_new_;

  // Generated message map functions
  //{{AFX_MSG(FolderCustomDialog)
  void OnOK() override;
  afx_msg void OnButtonHelp() override;
  BOOL OnInitDialog() override;
  afx_msg void OnButtonImport();
  afx_msg void OnButtonExport();
  afx_msg void ShowPreview();
  afx_msg CString RadioSelectorChagned();
  //}}AFX_MSG
  DECLARE_MESSAGE_MAP()
};
