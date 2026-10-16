// Document modified at : Saturday, March 20, 2010 9:21:26 PM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include <string>

#include "CERichEditMemoryStorage.h"

class CERichEditCtrl : public CRichEditCtrl {
 public:

  CERichEditCtrl();
  ~CERichEditCtrl() override;

  // Formatting
  // Character and Font Attributes
  int IsBold();
  int IsItalic();
  int IsUnderlined();
  int IsStrikeout();
  int IsProtected();
  int IsLinked();

  void SetBold();
  void SetItalic();
  void SetUnderlined();
  void SetStrikeout();
  void SetProtected();
  void SetLink();

  int GetFontSize();
  void SetFontSize(int n_point_size);
  CString GetFontName();
  void SetFontName(const CString str_font_name);
  void SetColour(COLORREF color);

  void PasteFromClipboard();
  void CopyToClipboard();

  // Paragraph Attributes
  int IsRight();
  int IsLeft();
  int IsCentered();
  int IsJustified();
  int IsBulleted();

  void SetRight();
  void SetLeft();
  void SetCenter();
  void SetJustify();
  void SetBullet();

  void InsertHBITMAP(HBITMAP bitmap);


  // Visual Appearance
  void SetWordWrap(const bool b_on = true, const int i_line_width = 0);
  // Formatting

 public:

  virtual BOOL AutoURLDetect(BOOL in_f_enable);
  void InitRichEdit();
  void FormatSelectionWithDefaultFont();
  void PrintRTF(HDC h_printer_dc, LPCWSTR doc_name);
  // UTF-16LE, CRLF paragraph separators, byte length excluding the wchar_t NUL.
  // Success includes empty text. Caller owns the malloc buffer and calls free.
  BOOL RtfToTxt(std::wstring* text);

 private:

  //{{AFX_VIRTUAL( CERichEditCtrl )

 public:

  virtual BOOL Create(DWORD in_dw_style, const RECT& in_rc_rect, CWnd* in_p_parent_wnd, UINT in_n_id);
  virtual BOOL CreateEx(DWORD dw_ex_style, DWORD dw_style, const RECT& rect, CWnd* p_parent_wnd, UINT n_id);

  //}}AFX_VIRTUAL

 protected:

  void ProcessRichLinkClick(NMHDR* notification, LRESULT* result);

  //{{AFX_MSG( CERichEditCtrl )
  //}}AFX_MSG

  DECLARE_MESSAGE_MAP()
};

class RichEditState {
 public:

  RichEditState();
  virtual ~RichEditState();

 public:

  HINSTANCE rich_edit_library_;
};

BOOL PASCAL AfxInitRichEditEx();

//{{AFX_INSERT_LOCATION}}
