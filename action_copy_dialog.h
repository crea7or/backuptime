// Document modified at : Thursday, April 20, 2017 3:50:08 AM , by user : Pavel , from computer : CREA7OR
#pragma once

#include "action_copy.h"
#include "action_dialog.h"

class ActionCopyDialog : public ActionDialog {
  // Construction

 public:

  ActionCopyDialog(ActionCopyPointer action, CWnd* parent_window = NULL);  // standard constructor

  // Dialog Data
  //{{AFX_DATA( ActionCopyDialog )
  enum { IDD = IDD_10_ACTION_COPY };

  CEAdvButton only_new_button_;
  CComboBox combo_box_full_type_;
  CButtonST button_help10_;
  CEListCtrl list_source_;
  CEListCtrl list_destination_;
  BOOL only_new_modified_;
  BOOL verify_;
  BOOL allow_decrypted_;
  DWORD full_every_value_;
  //}}AFX_DATA


  // Overrides
  // ClassWizard generated virtual function overrides
  //{{AFX_VIRTUAL( ActionCopyDialog )

 protected:

  void DoDataExchange(CDataExchange* data_exchange) override;  // DDX/DDV support
                                                               //}}AFX_VIRTUAL

  // Implementation

 protected:

  ActionCopyPointer action_;
  void ChangeDestinationSelection();
  void ChangeSourceSelection();
  void ReCalculateLayout() override;

  // Generated message map functions
  //{{AFX_MSG( ActionCopyDialog )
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
  afx_msg void OnChangeDestination(NMHDR* notification, LRESULT* result);
  afx_msg void OnChangeSource(NMHDR* notification, LRESULT* result);
  afx_msg void OnButtonSourceCustom();
  afx_msg void OnRclickListSource(NMHDR* notification, LRESULT* result);
  afx_msg void OnRclickListDestination(NMHDR* notification, LRESULT* result);
  //}}AFX_MSG
  DECLARE_MESSAGE_MAP()
};
