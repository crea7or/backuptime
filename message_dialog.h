// Document modified at : Sunday, December 01, 2002 06:49:01 PM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "CEResizeDialog.h"
#include "message.h"
#include "resource.h"

class MessageDialog : public CEResizeDialog {
  // Construction

 public:

  MessageDialog(MessagePointer message_entry, CWnd* parent_window = NULL);  // standard constructor

  // Dialog Data
  //{{AFX_DATA(MessageDialog)
  enum { IDD = IDD_0B_MESSAGE };

  CButtonST button_help0_b_;
  CStatic static_time_;
  CStatic static_text_;
  CStatic static_icon_;
  //}}AFX_DATA


  // Overrides
  // ClassWizard generated virtual function overrides
  //{{AFX_VIRTUAL(MessageDialog)

 protected:

  void DoDataExchange(CDataExchange* data_exchange) override;  // DDX/DDV support
                                                               //}}AFX_VIRTUAL

  // Implementation

 protected:

  MessagePointer message_;
  void ReCalculateLayout() override;

  // Generated message map functions
  //{{AFX_MSG(MessageDialog)
  BOOL OnInitDialog() override;
  afx_msg void OnButtonHelp() override;
  //}}AFX_MSG
  DECLARE_MESSAGE_MAP()
};
