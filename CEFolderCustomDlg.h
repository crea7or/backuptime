// Document modified at : Sunday, December 01, 2002 01:27:55 AM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "resource.h"
#include "CEResizeDialog.h"
#include "CEFolderCustom.h"
#include "CEAdvButton.h"

class CEFolderCustomDlg : public CEResizeDialog
{
  // Construction
public:
  CEFolderCustomDlg( LPFOLDERCUSTOM lp_ceFolder, CWnd* pParent = NULL );   // standard constructor

// Dialog Data
  //{{AFX_DATA(CEFolderCustomDlg)
  enum
  {
    IDD = IDD_0F_CUSTOM_FOLDER
  };
  CButtonST	m_ctrlButtonHelp0F;
  CComboBox	m_mfcComboHkey;
  CEAdvButton	m_ctrlRegistryData;
  CString	m_csDescription;
  CString	m_csConfiguration;
  //}}AFX_DATA


// Overrides
  // ClassWizard generated virtual function overrides
  //{{AFX_VIRTUAL(CEFolderCustomDlg)
protected:
  virtual void DoDataExchange( CDataExchange* pDX );    // DDX/DDV support
  //}}AFX_VIRTUAL

// Implementation
protected:

  void  ReCalculateLayout();
  LPFOLDERCUSTOM mp_ceFolder;

  // Generated message map functions
  //{{AFX_MSG(CEFolderCustomDlg)
  virtual void OnOK();
  afx_msg void OnButtonHelp();
  virtual BOOL OnInitDialog();
  afx_msg void OnButtonImport();
  afx_msg void OnButtonExport();
  afx_msg void ShowPreview();
  afx_msg void OnCheckRegistry();
  //}}AFX_MSG
  DECLARE_MESSAGE_MAP()
};
