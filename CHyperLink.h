// Document modified at : Monday, June 24, 2002 04:39:48 PM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

class CHyperLink : public CStatic {
  // Construction/destruction

 public:

  CHyperLink();
  ~CHyperLink() override;

  // Attributes

 public:

  // Operations

 public:

  void SetURL(CString str_url);

  void SetLinkCursor(HCURSOR h_cursor) {
    link_cursor_ = h_cursor;
  }

  // Overrides
  // ClassWizard generated virtual function overrides
  //{{AFX_VIRTUAL( CHyperLink )

 public:

  BOOL PreTranslateMessage(MSG* message) override;

 protected:

  void PreSubclassWindow() override;
  //}}AFX_VIRTUAL

  // Implementation

 protected:

  HINSTANCE GotoURL(LPCWSTR url, int showcmd);
  void PositionWindow();

  // Protected attributes

 protected:

  COLORREF link_colour_, visited_colour_;  // Hyperlink colours
  BOOL visited_;                           // Has it been visited?
  BOOL underline_;                         // underline hyperlink?
  BOOL adjust_to_fit_;                     // Adjust window size to fit text?
  CString url_;                            // hyperlink URL
  CFont font_;                             // Underline font if necessary
  HCURSOR link_cursor_;                    // Cursor for hyperlink
                                           //    CToolTipCtrl m_ctrlToolTip;							// The tooltip

  // Generated message map functions

 protected:

  //{{AFX_MSG( CHyperLink )
  afx_msg HBRUSH CtlColor(CDC* device_context, UINT n_ctl_color);
  afx_msg BOOL OnSetCursor(CWnd* window, UINT n_hit_test, UINT message);
  //}}AFX_MSG
  afx_msg void OnClicked();
  DECLARE_MESSAGE_MAP()
};
