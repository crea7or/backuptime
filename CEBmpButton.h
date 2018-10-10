// Document modified at : Friday, November 15, 2002 04:05:28 AM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "CMemDC.h"

class CEBmpButton : public CButton
{
  // Construction
public:
  CEBmpButton();

  // Attributes
public:

  // Operations
public:

  // Overrides
    // ClassWizard generated virtual function overrides
    //{{AFX_VIRTUAL(CEBmpButton)
    //}}AFX_VIRTUAL

  // Implementation
public:
  virtual ~CEBmpButton();

  // Generated message map functions
protected:
  //{{AFX_MSG(CEBmpButton)
    // NOTE - the ClassWizard will add and remove member functions here.
  //}}AFX_MSG

  DECLARE_MESSAGE_MAP()
};

typedef CEBmpButton* LPBMPBUTTON;
