// Document modified at : Monday, March 22, 2010 2:48:34 AM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include <afxtempl.h>

#include <vector>

class CEAdvButton : public CButton {
  // Construction

 public:

  CEAdvButton();

  // Attributes

 public:

  // Operations

 public:

  void AddControlToList(const int control_id);
  void ClearList();
  void SetCheck(const int n_check);

  void SetMonitorAdvButtonsInside(const BOOL monitor) {
    monitor_adv_buttons_inside_ = monitor;
  }

  //	void SetCheck( const BOOL l_boolCheck );

  // Overrides
  // ClassWizard generated virtual function overrides
  //{{AFX_VIRTUAL(CEAdvButton)

 protected:

  //}}AFX_VIRTUAL

  // Implementation

 public:

  ~CEAdvButton() override;

  void SetInvert(BOOL invert) {
    invert_ = invert;
  };

  // Generated message map functions

 protected:

  void EnableList(BOOL enable);
  BOOL invert_;
  BOOL monitor_adv_buttons_inside_;

  //{{AFX_MSG(CEAdvButton)
  afx_msg BOOL OnClicked();
  //}}AFX_MSG

  std::vector<int> control_ids_;

  DECLARE_MESSAGE_MAP()
};
