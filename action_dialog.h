// Document modified at : Sunday, December 01, 2002 04:25:33 PM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "CEResizeDialog.h"
#include "action.h"
#include "resource.h"

enum ACTION_DLG_FLAG { CLEAN_USE = 0, DO_NOT_USE_INFO = 1 };

class ActionDialog : public CEResizeDialog {
  // Construction

 public:

  ActionDialog(ACTION_DLG_FLAG l_enFlags, LPACTION lp_ceAction, UINT l_uintDlgID, CWnd* pParent = NULL);  // standard constructor

  // Dialog Data
  //{{AFX_DATA( ActionDialog )
  // NOTE: the ClassWizard will add data members here
  CString m_csAlias;
  CString m_csDescription;
  CString m_csInfo;
  //}}AFX_DATA


  // Overrides
  // ClassWizard generated virtual function overrides
  //{{AFX_VIRTUAL( ActionDialog )

 protected:

  virtual void DoDataExchange(CDataExchange* pDX);  // DDX/DDV support
                                                    //}}AFX_VIRTUAL

  // Implementation

 protected:

  void ReCalculateLayout() {};

  LPACTION mp_ceSmplAction;
  BOOL CheckAndSaveAlias();
  ACTION_DLG_FLAG m_enFlags;

  // Generated message map functions
  //{{AFX_MSG( ActionDialog )
  //}}AFX_MSG
  DECLARE_MESSAGE_MAP()
};
