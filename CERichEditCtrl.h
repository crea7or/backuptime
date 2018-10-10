// Document modified at : Saturday, March 20, 2010 9:21:26 PM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "CERichEditMemoryStorage.h"

class CERichEditCtrl : public CRichEditCtrl
{
public:

  CERichEditCtrl();
  virtual ~CERichEditCtrl();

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

  //	BOOL InsertBitmap( HBITMAP l_hBmp );
  //	BOOL InsertBitmapFromFile( CString l_csFileName );
  //	BOOL InsertBitmapFromClipboard();

  int  GetFontSize();
  void SetFontSize( int nPointSize );
  CString GetFontName();
  void SetFontName( const CString strFontName );
  void SetColour( COLORREF color );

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

  void InsertHBITMAP( HBITMAP l_hBitmap );


  // Visual Appearance
  void SetWordWrap( const bool bOn = true, const int iLineWidth = 0 );

  // Formatting

public:

  virtual BOOL AutoURLDetect( BOOL in_fEnable );
  void InitRichEdit();
  //	void InitRichEditFormat();

  void FormatSelectionWithDefaultFont();
  void PrintRTF( HDC hPrinterDC, LPCTSTR lp_strDocName );

  BOOL RtfToTxt( LPBYTE& lp_byteBuffer, DWORD& l_dwordBufferSize );

private:


  //{{AFX_VIRTUAL( CERichEditCtrl )
public:

  virtual BOOL Create( DWORD in_dwStyle, const RECT& in_rcRect, CWnd* in_pParentWnd, UINT in_nID );
  virtual BOOL CreateEx( DWORD dwExStyle, DWORD dwStyle, const RECT& rect, CWnd* pParentWnd, UINT nID );

  //}}AFX_VIRTUAL

protected:

  //	void ConvertColorrefToRtf( COLORREF* lp_crSrc, DWORD l_dwordCountOfColorRefs, LPBYTE lp_byteOut, DWORD l_dwordBufferSize );
  void ProcessRichLinkClick( NMHDR* pNMHDR, LRESULT* pResult );

  //{{AFX_MSG( CERichEditCtrl )
  //}}AFX_MSG

  DECLARE_MESSAGE_MAP()
};


class _AFX_RICHEDITEX_STATE
{
public:

  _AFX_RICHEDITEX_STATE();
  virtual ~_AFX_RICHEDITEX_STATE();

public:

  HINSTANCE m_hInstRichEdit20;

};

BOOL PASCAL AfxInitRichEditEx();


//{{AFX_INSERT_LOCATION}}
