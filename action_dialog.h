// Document modified at : Sunday, December 01, 2002 04:25:33 PM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "CEResizeDialog.h"
#include "action.h"
#include "resource.h"

enum ActionDialogFlags { CLEAN_USE = 0, DO_NOT_USE_INFO = 1 };

class ActionDialog : public CEResizeDialog {
  // Construction

 public:

  ActionDialog(ActionDialogFlags flags, ActionPointer action, UINT dialog_id, CWnd* parent_window = NULL);  // standard constructor

  // Dialog Data
  //{{AFX_DATA( ActionDialog )
  // NOTE: the ClassWizard will add data members here
  CString alias_;
  CString description_;
  CString info_;
  //}}AFX_DATA


  // Overrides
  // ClassWizard generated virtual function overrides
  //{{AFX_VIRTUAL( ActionDialog )

 protected:

  void DoDataExchange(CDataExchange* data_exchange) override;  // DDX/DDV support
                                                               //}}AFX_VIRTUAL

  // Implementation

 protected:

  void ReCalculateLayout() override {};

  ActionPointer action_;
  BOOL CheckAndSaveAlias();
  ActionDialogFlags flags_;

  // Generated message map functions
  //{{AFX_MSG( ActionDialog )
  //}}AFX_MSG
  DECLARE_MESSAGE_MAP()
};
