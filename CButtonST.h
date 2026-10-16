// Document modified at : Friday, November 15, 2002 04:05:28 AM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "CEMemDC.h"

class CButtonST : public CButton {
  // Construction

 public:

  CButtonST();
  ~CButtonST() override;

 public:

  // Overrides
  // ClassWizard generated virtual function overrides
  //{{AFX_VIRTUAL( CButtonST )

 public:

  void DrawItem(LPDRAWITEMSTRUCT lp_draw_item_struct) override;
  //   virtual BOOL PreTranslateMessage( MSG* pMsg );

 protected:

  void PreSubclassWindow() override;
  virtual LRESULT DefWindowProc(UINT message, WPARAM wParam, LPARAM lParam);
  //}}AFX_VIRTUAL

  // Implementation

 public:

  void DeleteIcon();
  void SetIcon(int n_icon_in_id);

 protected:

  //{{AFX_MSG( CButtonST )
  afx_msg void OnCaptureChanged(CWnd* window);
  afx_msg void OnKillFocus(CWnd* new_window);
  afx_msg void OnMouseMove(UINT flags, CPoint point);
  //}}AFX_MSG

  DECLARE_MESSAGE_MAP()

 private:

  void DrawTheIcon(CDC* device_context, CString* title, RECT* rc_item, CRect* caption_rect, BOOL is_pressed, BOOL is_disabled);
  HICON CreateGrayscaleIcon(HICON h_icon);

  BOOL mouse_on_button_;
  BOOL is_default_;

  HICON icon_in_;
  HICON icon_gray_;
  /*    HBITMAP m_hBmpIn;
      HBITMAP m_hBmpGray;*/

  BYTE icon_height_;
  BYTE icon_width_;

  COLORREF color_bg_;
  COLORREF color_fg_;
};
