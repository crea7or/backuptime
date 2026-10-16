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

  FolderDialog(LPFOLDER lp_ceFolder, CWnd* pParent = NULL);  // standard constructor

  // Dialog Data
  //{{AFX_DATA(CEFolderDlg)
  enum { IDD = IDD_09_FOLDER };

  CButtonST m_ctrlButtonHelp09;
  CComboBox m_mfcComboCtrl;
  CEListCtrl m_ctrlFolderList;
  CEListCtrl m_ctrlFiltersList;
  BOOL m_boolContentOnly;
  BOOL m_boolSubFolders;
  BOOL m_boolFilterSymLinks;
  BOOL m_boolFilterFolders;
  BOOL m_boolFilterHidden;
  BOOL m_boolFilterSystem;
  //}}AFX_DATA

  LPFOLDER mp_ceFolder;
  void ChangeFiltersSelection();
  void ReCalculateLayout();

  // Overrides
  // ClassWizard generated virtual function overrides
  //{{AFX_VIRTUAL(CEFolderDlg)

 protected:

  virtual void DoDataExchange(CDataExchange* pDX);  // DDX/DDV support
                                                    //}}AFX_VIRTUAL

  // Implementation

 protected:


  FoldersContainer m_ceFolders;
  FilesFolder* original_;
  std::unique_ptr<FilesFolder> working_;

  // Generated message map functions
  //{{AFX_MSG(CEFolderDlg)
  afx_msg void Add();
  afx_msg void Edit();
  afx_msg void Delete();
  virtual BOOL OnInitDialog();
  afx_msg void OnDblClickListFilters(NMHDR* pNMHDR, LRESULT* pResult);
  afx_msg void OnSelChangeFilterMode();
  virtual void OnOK();
  afx_msg void OnButtonHelp();
  afx_msg void OnCheckOnlyContent();
  afx_msg void OnCheckSubfolders();
  afx_msg void OnItemchangedListFilters(NMHDR* pNMHDR, LRESULT* pResult);
  afx_msg void OnDblclkListFolder(NMHDR* pNMHDR, LRESULT* pResult);
  afx_msg void OnCheckFilterFolderNames();
  afx_msg void OnCheckFilterHiddenFiles();
  afx_msg void OnCheckFilterSystemFiles();
  afx_msg void OnCheckFilterSymLinks();
  //}}AFX_MSG
  DECLARE_MESSAGE_MAP()
};
