// Document modified at : Sunday, December 01, 2002 01:27:55 AM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "CEAdvButton.h"
#include "CEResizeDialog.h"
#include "folder_custom.h"
#include "resource.h"

class FolderCustomDialog : public CEResizeDialog {
  // Construction

 public:

  FolderCustomDialog(LPFOLDERCUSTOM lp_ceFolder, CWnd* pParent = NULL);  // standard constructor

  // Dialog Data
  //{{AFX_DATA(FolderCustomDialog)
  enum { IDD = IDD_0F_CUSTOM_FOLDER };

  CButtonST m_ctrlButtonHelp0F;
  CComboBox m_mfcComboHkey;
  CString m_csDescription;
  CString m_csEnvironmentConfig;
  CString m_csEventConfig;
  CString m_csRegistryPath;
  //}}AFX_DATA


  // Overrides
  // ClassWizard generated virtual function overrides
  //{{AFX_VIRTUAL(FolderCustomDialog)

 protected:

  virtual void DoDataExchange(CDataExchange* pDX);  // DDX/DDV support
                                                    //}}AFX_VIRTUAL

  // Implementation

 protected:

  void EnableControl(UINT controlId, BOOL enable);
  void ReCalculateLayout();
  LPFOLDERCUSTOM mp_ceFolder;
  CUSTOM_FOLDER_TYPE customTypeNew;

  // Generated message map functions
  //{{AFX_MSG(FolderCustomDialog)
  virtual void OnOK();
  afx_msg void OnButtonHelp();
  virtual BOOL OnInitDialog();
  afx_msg void OnButtonImport();
  afx_msg void OnButtonExport();
  afx_msg void ShowPreview();
  afx_msg CString RadioSelectorChagned();
  //}}AFX_MSG
  DECLARE_MESSAGE_MAP()
};
