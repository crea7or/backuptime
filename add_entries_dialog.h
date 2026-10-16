// Document modified at : Sunday, May 16, 2010 4:08:46 AM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "CEResizeDialog.h"
#include "abstract_container.h"
#include "entry.h"

class AddEntriesDialog : public CEResizeDialog {
  // Construction

 public:

  AddEntriesDialog(AbstractContainerPointer source,
                   AbstractContainerPointer destination,
                   CWnd* parent_window = NULL);  // standard constructor

  // Dialog Data
  //{{AFX_DATA(CEAddEntrysDlg)
  enum { IDD = IDD_08_ADD_ENTRIES };

  CButtonST button_help08_;
  CEListCtrl list_ctrl_;
  //}}AFX_DATA


  // Overrides
  // ClassWizard generated virtual function overrides
  //{{AFX_VIRTUAL(CEAddEntrysDlg)

 protected:

  void DoDataExchange(CDataExchange* data_exchange) override;  // DDX/DDV support
                                                               //}}AFX_VIRTUAL

 public:

  EntryPointer GetAddedAction() {
    return added_action_;
  }

  // Implementation

 protected:

  void ReCalculateLayout() override;

  BOOL CopyItem(int item_index);
  int added_;
  int duplicate_count_;
  EntryPointer added_action_;

  AbstractContainerPointer source_;
  AbstractContainerPointer destination_;

  // Generated message map functions
  //{{AFX_MSG(CEAddEntrysDlg)
  void OnOK() override;
  BOOL OnInitDialog() override;
  afx_msg void NewEntry();
  afx_msg void OnDblClickList(NMHDR* notification, LRESULT* result);
  afx_msg void OnButtonHelp() override;
  //}}AFX_MSG
  DECLARE_MESSAGE_MAP()
};
