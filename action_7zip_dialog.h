// Document modified at : Thursday, April 20, 2017 3:50:09 AM , by user : Pavel , from computer : CREA7OR
#pragma once

#include "action_7zip.h"
#include "action_dialog.h"

class Action7zipDialog : public ActionDialog {
  // Construction

 public:

  Action7zipDialog(Action7zipPointer action, CWnd* parent_window = NULL);  // standard constructor

  // Dialog Data
  //{{AFX_DATA(Action7zipDialog)
  enum { IDD = IDD_16_ACTION_7ZIP };

  CButtonST button_help16_;
  CEListCtrl list_source_;
  CEListCtrl list_destination_;
  CEAdvButton only_new_button_;
  CComboBox combo_box_full_type_;
  BOOL only_new_modified_;
  DWORD full_every_value_;
  //}}AFX_DATA


  // Overrides
  // ClassWizard generated virtual function overrides
  //{{AFX_VIRTUAL(Action7zipDialog)

 protected:

  void DoDataExchange(CDataExchange* data_exchange) override;  // DDX/DDV support
                                                               //}}AFX_VIRTUAL

  // Implementation

 protected:

  Action7zipPointer action_;
  void ChangeDestinationSelection();
  void ChangeSourceSelection();
  void ShowPreview();
  void ReCalculateLayout() override;

  // Generated message map functions
  //{{AFX_MSG(Action7zipDialog)
  BOOL OnInitDialog() override;
  afx_msg void DestinationAdd();
  afx_msg void SourceAdd();
  afx_msg void SourceFolderEdit();
  void OnOK() override;
  afx_msg void DblClickListSource(NMHDR* notification, LRESULT* result);
  afx_msg void DblClickListDestination(NMHDR* notification, LRESULT* result);
  afx_msg void SourceDelete();
  afx_msg void DestinationDelete();
  afx_msg void OnButtonHelp() override;
  afx_msg void DestinationAddDynamic();
  afx_msg void DestinationEdit();
  afx_msg void OnChangeZipName();
  afx_msg void OnChangeDestination(NMHDR* notification, LRESULT* result);
  afx_msg void OnChangeSource(NMHDR* notification, LRESULT* result);
  afx_msg void OnButtonSourceCustom();
  afx_msg void OnRclickListSource(NMHDR* notification, LRESULT* result);
  afx_msg void OnRclickListDestination(NMHDR* notification, LRESULT* result);
  //}}AFX_MSG
  DECLARE_MESSAGE_MAP()
};
