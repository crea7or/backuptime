// Document modified at : Sunday, April 25, 2010 8:30:46 PM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "resource.h"

class CESettingsDlg : public CEDialog {
  // Construction

 public:

  CESettingsDlg(CWnd* parent_window = NULL);  // standard constructor

  // Dialog Data
  //{{AFX_DATA(CESettingsDlg)
  enum { IDD = IDD_0C_SETTINGS };

  CEAdvButton beep_checkbox_;
  CButtonST help_button_;
  CComboBox language_ctrl_;
  BOOL check_folders_size_;
  BOOL run_minimized_;
  BOOL list_grid_;
  BOOL start_at_boot_;
  BOOL system_tray_icon_;
  int entries_in_log_;
  BOOL ask_before_exit_;
  BOOL beep_on_errors_;
  BOOL beep_on_speaker_;
  BOOL check_for_updates_;
  BOOL include_copied_files_in_log_;
  //}}AFX_DATA


  // Overrides
  // ClassWizard generated virtual function overrides
  //{{AFX_VIRTUAL(CESettingsDlg)

 protected:

  void DoDataExchange(CDataExchange* data_exchange) override;  // DDX/DDV support
                                                               //}}AFX_VIRTUAL

  // Implementation

 protected:

  // Generated message map functions
  //{{AFX_MSG(CESettingsDlg)
  BOOL OnInitDialog() override;
  void OnOK() override;
  afx_msg void SelectLanguage();
  afx_msg void OnButtonHelp() override;
  //}}AFX_MSG
  DECLARE_MESSAGE_MAP()
};
