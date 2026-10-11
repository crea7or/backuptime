// Document modified at : Sunday, December 01, 2002 06:49:01 PM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "CEResizeDialog.h"
#include "message.h"
#include "resource.h"

class MessageDialog : public CEResizeDialog {
  // Construction

 public:

  MessageDialog(LPMESSAGE lp_ceMessage, CWnd* pParent = NULL);  // standard constructor

  // Dialog Data
  //{{AFX_DATA(MessageDialog)
  enum { IDD = IDD_0B_MESSAGE };

  CButtonST m_ctrlButtonHelp0B;
  CStatic m_ctrlStaticTime;
  CStatic m_ctrlStaticText;
  CStatic m_ctrlStaticIcon;
  //}}AFX_DATA


  // Overrides
  // ClassWizard generated virtual function overrides
  //{{AFX_VIRTUAL(MessageDialog)

 protected:

  virtual void DoDataExchange(CDataExchange* pDX);  // DDX/DDV support
                                                    //}}AFX_VIRTUAL

  // Implementation

 protected:

  LPMESSAGE mp_ceMessage;
  virtual void ReCalculateLayout();

  // Generated message map functions
  //{{AFX_MSG(MessageDialog)
  virtual BOOL OnInitDialog();
  afx_msg void OnButtonHelp();
  //}}AFX_MSG
  DECLARE_MESSAGE_MAP()
};
