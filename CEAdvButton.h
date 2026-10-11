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

  void AddControlToList(const int l_intID);
  void ClearList();
  void SetCheck(const int nCheck);

  void SetMonitorAdvButtonsInside(const BOOL l_boolMonitor) {
    m_boolMonitorAdvButtonsInside = l_boolMonitor;
  }

  //	void SetCheck( const BOOL l_boolCheck );

  // Overrides
  // ClassWizard generated virtual function overrides
  //{{AFX_VIRTUAL(CEAdvButton)

 protected:

  //}}AFX_VIRTUAL

  // Implementation

 public:

  virtual ~CEAdvButton();

  void SetInvert(BOOL l_boolInvert) {
    m_boolInvert = l_boolInvert;
  };

  // Generated message map functions

 protected:

  void EnableList(BOOL l_boolEnable);
  BOOL m_boolInvert;
  BOOL m_boolMonitorAdvButtonsInside;

  //{{AFX_MSG(CEAdvButton)
  afx_msg BOOL OnClicked();
  //}}AFX_MSG

  std::vector<int> m_caIDs;

  DECLARE_MESSAGE_MAP()
};
