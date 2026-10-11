// Document modified at : Friday, August 02, 2002 11:50:33 PM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "action_dialog.h"
#include "action_play_sound.h"

class ActionPlaySoundDialog : public ActionDialog {
  // Construction

 public:

  ActionPlaySoundDialog(LPACTIONPLAYSOUND lp_ceAction, CWnd* pParent = NULL);  // standard constructor

  // Dialog Data
  //{{AFX_DATA(ActionPlaySoundDialog)
  enum { IDD = IDD_12_ACTION_PLAYSOUND };

  CButtonST m_ctrlButtonHelp12;
  //}}AFX_DATA


  // Overrides
  // ClassWizard generated virtual function overrides
  //{{AFX_VIRTUAL(ActionPlaySoundDialog)

 protected:

  virtual void DoDataExchange(CDataExchange* pDX);  // DDX/DDV support
                                                    //}}AFX_VIRTUAL

  // Implementation

 protected:

  LPACTIONPLAYSOUND mp_ceAction;

  // Generated message map functions
  //{{AFX_MSG(ActionPlaySoundDialog)
  afx_msg void OnBrowse();
  virtual void OnOK();
  virtual BOOL OnInitDialog();
  afx_msg void OnButtonHelp();
  //}}AFX_MSG
  DECLARE_MESSAGE_MAP()
};
