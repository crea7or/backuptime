// Document modified at : Friday, August 02, 2002 11:50:33 PM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "action_dialog.h"
#include "action_play_sound.h"

class ActionPlaySoundDialog : public ActionDialog {
  // Construction

 public:

  ActionPlaySoundDialog(ActionPlaySoundPointer action, CWnd* parent_window = NULL);  // standard constructor

  // Dialog Data
  //{{AFX_DATA(ActionPlaySoundDialog)
  enum { IDD = IDD_12_ACTION_PLAYSOUND };

  CButtonST button_help12_;
  //}}AFX_DATA


  // Overrides
  // ClassWizard generated virtual function overrides
  //{{AFX_VIRTUAL(ActionPlaySoundDialog)

 protected:

  void DoDataExchange(CDataExchange* data_exchange) override;  // DDX/DDV support
                                                               //}}AFX_VIRTUAL

  // Implementation

 protected:

  ActionPlaySoundPointer action_;

  // Generated message map functions
  //{{AFX_MSG(ActionPlaySoundDialog)
  afx_msg void OnBrowse();
  void OnOK() override;
  BOOL OnInitDialog() override;
  afx_msg void OnButtonHelp() override;
  //}}AFX_MSG
  DECLARE_MESSAGE_MAP()
};
