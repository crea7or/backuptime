// Document modified at : Saturday, October 15, 2016 11:30:05 PM , by user : Pavel , from computer : CREA7OR
#pragma once

#include <memory>

#include "CEListCtrl.h"
#include "CEResizeDialog.h"
#include "files_folder.h"
#include "folders_container.h"
#include "resource.h"

class FolderDialog : public CEResizeDialog {
  // Construction

 public:

  FolderDialog(FilesFolderPointer folder, CWnd* parent_window = NULL);  // standard constructor

  // Dialog Data
  //{{AFX_DATA(CEFolderDlg)
  enum { IDD = IDD_09_FOLDER };

  CButtonST button_help09_;
  CComboBox combo_ctrl_;
  CEListCtrl folder_list_;
  CEListCtrl filters_list_;
  BOOL content_only_;
  BOOL sub_folders_;
  BOOL filter_sym_links_;
  BOOL filter_folders_;
  BOOL filter_hidden_;
  BOOL filter_system_;
  //}}AFX_DATA

  FilesFolderPointer folder_;
  void ChangeFiltersSelection();
  void ReCalculateLayout() override;

  // Overrides
  // ClassWizard generated virtual function overrides
  //{{AFX_VIRTUAL(CEFolderDlg)

 protected:

  void DoDataExchange(CDataExchange* data_exchange) override;  // DDX/DDV support
                                                               //}}AFX_VIRTUAL

  // Implementation

 protected:


  FoldersContainer folders_;
  FilesFolder* original_;
  std::unique_ptr<FilesFolder> working_;

  // Generated message map functions
  //{{AFX_MSG(CEFolderDlg)
  afx_msg void Add();
  afx_msg void Edit();
  afx_msg void Delete();
  BOOL OnInitDialog() override;
  afx_msg void OnDblClickListFilters(NMHDR* notification, LRESULT* result);
  afx_msg void OnSelChangeFilterMode();
  void OnOK() override;
  afx_msg void OnButtonHelp() override;
  afx_msg void OnCheckOnlyContent();
  afx_msg void OnCheckSubfolders();
  afx_msg void OnItemchangedListFilters(NMHDR* notification, LRESULT* result);
  afx_msg void OnDblclkListFolder(NMHDR* notification, LRESULT* result);
  afx_msg void OnCheckFilterFolderNames();
  afx_msg void OnCheckFilterHiddenFiles();
  afx_msg void OnCheckFilterSystemFiles();
  afx_msg void OnCheckFilterSymLinks();
  //}}AFX_MSG
  DECLARE_MESSAGE_MAP()
};
