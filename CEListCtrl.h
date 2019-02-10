// Document modified at : Tuesday, March 24, 2009 11:56:18 PM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "entry.h"
#include <afxcmn.h>

class AbstractContainer;

class CEListCtrl : public CListCtrl
{
  // Construction
public:
  CEListCtrl();
  virtual ~CEListCtrl();

  void SubclassList( UINT l_uintID, CWnd* lp_cWnd );

  BOOL CtrlAddItem( const LPENTRY );
  BOOL CtrlDeleteItem( const LPENTRY );
  BOOL CtrlMoveUpItem( const LPENTRY lp_ceItem );
  int GetSelectedItem( int &l_intSelected );
  int GetColumnsCount();
  int GetColumnsSize();
  void AllowAutoResize( const BOOL l_boolResize )
  {
    m_boolAllowAutoResize = l_boolResize;
  };
  void DeleteAllColumns();
  void CheckColumnsWidth();
  int FindByData( const DWORD l_dwordData );
  void CtrlSetContainer( AbstractContainer* lp_ceContainer )
  {
    mp_ceContainer = lp_ceContainer;
  };

  void MakeLastVisible();

protected:

  AbstractContainer* mp_ceContainer;

  // Overrides
    // ClassWizard generated virtual function overrides
    //{{AFX_VIRTUAL(CEListCtrl)
    //}}AFX_VIRTUAL

  // Implementation
public:

  virtual BOOL DeleteAllItems();
  virtual BOOL DeleteItem( int nItem );

protected:


  CRect m_mfcWndRect;
  BOOL m_boolShowed;
  BOOL m_boolAllowAutoResize;

  //	void SetLastColumnSize( int );

    // Generated message map functions
protected:
  //{{AFX_MSG(CEListCtrl)
  afx_msg void OnGetdispinfo( NMHDR* pNMHDR, LRESULT* pResult );
  afx_msg void OnSize( UINT nType, int cx, int cy );
  afx_msg void OnWindowPosChanging( WINDOWPOS FAR* lpwndpos );
  afx_msg void OnWindowPosChanged( WINDOWPOS FAR* lpwndpos );
  //}}AFX_MSG

  DECLARE_MESSAGE_MAP()
};

typedef CEListCtrl* LPELISTCTRL;

