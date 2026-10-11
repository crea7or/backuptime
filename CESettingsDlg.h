// Document modified at : Sunday, April 25, 2010 8:30:46 PM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "resource.h"

class CESettingsDlg : public CEDialog {
  // Construction

 public:

  CESettingsDlg(CWnd* pParent = NULL);  // standard constructor

  // Dialog Data
  //{{AFX_DATA(CESettingsDlg)
  enum { IDD = IDD_0C_SETTINGS };

  CEAdvButton m_ctrlBeepCheckbox;
  CButtonST m_ctrlButtonHelp0C;
  CComboBox m_mfcLanguageCtrl;
  BOOL checkFoldersSize;
  BOOL runMinimized;
  BOOL listCtrlGrid;
  BOOL startAtBoot;
  BOOL systemTrayIcon;
  int entriesInLog;
  BOOL askBeforeExit;
  BOOL beepOnErrors;
  BOOL beepOnSpeaker;
  BOOL checkForUpdates;
  BOOL includeCopiedFilesInLog;
  //}}AFX_DATA


  // Overrides
  // ClassWizard generated virtual function overrides
  //{{AFX_VIRTUAL(CESettingsDlg)

 protected:

  virtual void DoDataExchange(CDataExchange* pDX);  // DDX/DDV support
                                                    //}}AFX_VIRTUAL

  // Implementation

 protected:

  // Generated message map functions
  //{{AFX_MSG(CESettingsDlg)
  virtual BOOL OnInitDialog();
  virtual void OnOK();
  afx_msg void SelectLanguage();
  afx_msg void OnButtonHelp();
  //}}AFX_MSG
  DECLARE_MESSAGE_MAP()
};
