// Document modified at : Monday, April 29, 2002 03:41:48 AM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include <afxtempl.h>

#include <vector>

class CECheckStatic : public CStatic {
  // Construction

 public:

  CECheckStatic();

  // Attributes

 public:

  // Operations

 public:

  // Overrides
  // ClassWizard generated virtual function overrides
  //{{AFX_VIRTUAL(CECheckStatic)

 public:

 protected:

  BOOL OnCommand(WPARAM wParam, LPARAM lParam) override;
  //}}AFX_VIRTUAL

 public:

  void AddItem(int ID);       // Adds a control to the custom list
  void ClearItems();          // Empties the custom list
  void SetCheck(BOOL check);  // Sets the check state and toggles dialog items
  BOOL GetCheck();

  // Implementation

 public:

  ~CECheckStatic() override;
  BOOL Init();  // Though shalt always call this before using my class.
                // Generated message map functions

 protected:

  //{{AFX_MSG(CECheckStatic)
  //}}AFX_MSG

  CButton check_box_;
  CRect rc_static_;

  std::vector<int> items_list_;
  std::vector<int> control_ids_;

  DECLARE_MESSAGE_MAP()
};
