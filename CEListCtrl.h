// Document modified at : Tuesday, March 24, 2009 11:56:18 PM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include <afxcmn.h>

#include "entry.h"

class AbstractContainer;

class CEListCtrl : public CListCtrl {
  // Construction

 public:

  CEListCtrl();
  ~CEListCtrl() override;

  void SubclassList(UINT control_id, CWnd* c_wnd);

  BOOL CtrlAddItem(const EntryPointer);
  BOOL CtrlDeleteItem(const EntryPointer);
  BOOL CtrlMoveUpItem(const EntryPointer item);
  int GetSelectedItem(int& selected);
  int GetColumnsCount();
  int GetColumnsSize();

  void AllowAutoResize(const BOOL resize) {
    allow_auto_resize_ = resize;
  };

  void DeleteAllColumns();
  void CheckColumnsWidth();
  int FindByData(const DWORD_PTR language_id);

  void CtrlSetContainer(AbstractContainer* container) {
    container_ = container;
  };

  void MakeLastVisible();

 protected:

  AbstractContainer* container_;

  // Overrides
  // ClassWizard generated virtual function overrides
  //{{AFX_VIRTUAL(CEListCtrl)
  //}}AFX_VIRTUAL

  // Implementation

 public:

  virtual BOOL DeleteAllItems();
  virtual BOOL DeleteItem(int n_item);

 protected:


  CRect wnd_rect_;
  BOOL shown_;
  BOOL allow_auto_resize_;

  //	void SetLastColumnSize( int );

  // Generated message map functions

 protected:

  //{{AFX_MSG(CEListCtrl)
  afx_msg void OnGetdispinfo(NMHDR* notification, LRESULT* result);
  afx_msg void OnSize(UINT n_type, int cx, int cy);
  afx_msg void OnWindowPosChanging(WINDOWPOS FAR* lpwndpos);
  afx_msg void OnWindowPosChanged(WINDOWPOS FAR* lpwndpos);
  //}}AFX_MSG

  DECLARE_MESSAGE_MAP()
};

using CEListCtrlPointer = CEListCtrl*;
