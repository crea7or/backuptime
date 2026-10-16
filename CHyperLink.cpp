// Document modified at : Monday, June 24, 2002 04:39:48 PM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"

#include "CHyperLink.h"

#include "resource.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

CHyperLink::CHyperLink() {
  link_colour_ = RGB(0, 0, 238);       // Blue
  visited_colour_ = RGB(85, 26, 139);  // Purple
  visited_ = FALSE;                    // Hasn't been visited yet.
  underline_ = TRUE;                   // Underline the link?
  adjust_to_fit_ = TRUE;               // Resize the window to fit the text?
}

CHyperLink::~CHyperLink() {
  if ((HFONT)font_)
    font_.DeleteObject();
}

BEGIN_MESSAGE_MAP(CHyperLink, CStatic)
//{{AFX_MSG_MAP( CHyperLink )
ON_CONTROL_REFLECT(STN_CLICKED, &CHyperLink::OnClicked)
ON_WM_CTLCOLOR_REFLECT()
ON_WM_SETCURSOR()
//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CHyperLink message handlers

BOOL CHyperLink::PreTranslateMessage(MSG* message) {
  //   m_ctrlToolTip.RelayEvent( pMsg );
  return CStatic::PreTranslateMessage(message);
}

HBRUSH CHyperLink::CtlColor(CDC* device_context, UINT) {
  //	ASSERT( nCtlColor == CTLCOLOR_STATIC );

  // Set the approriate colour
  if (visited_)
    device_context->SetTextColor(visited_colour_);
  else
    device_context->SetTextColor(link_colour_);

  // Set underline font if required
  if (underline_) {

    if (!(HFONT)font_) {  // Create font only once.
      LOGFONT lf;
      GetFont()->GetLogFont(&lf);
      lf.lfUnderline = TRUE;
      font_.CreateFontIndirect(&lf);
    }

    device_context->SelectObject(&font_);
  }

  // transparent text.
  device_context->SetBkMode(TRANSPARENT);
  return (HBRUSH)GetStockObject(NULL_BRUSH);
}

BOOL CHyperLink::OnSetCursor(CWnd* /*pWnd*/, UINT /*nHitTest*/, UINT /*message*/) {
  ::SetCursor(link_cursor_);
  return TRUE;
}

void CHyperLink::PreSubclassWindow() {
  // We want to get mouse clicks via STN_CLICKED
  DWORD dw_style = GetStyle();
  ::SetWindowLong(m_hWnd, GWL_STYLE, dw_style | SS_NOTIFY);

  // Set the URL as the window text
  if (url_.IsEmpty()) {
    GetWindowText(url_);
  }

  // Check that the window text isn't empty. If it is, set it as the URL.
  CString str_wnd_text;
  GetWindowText(str_wnd_text);
  if (str_wnd_text.IsEmpty()) {
    ASSERT(!url_.IsEmpty());  // Window and URL both empty. DUH!
    SetWindowText(url_);
  }

  // Adjust size of window to fit URL if necessary
  PositionWindow();

  // Load up the ( standard ) hyperlink cursor
  link_cursor_ = AfxGetApp()->LoadStandardCursor(IDC_ARROW);

  // Create the tooltip
  //  CRect rect;
  //  GetClientRect( rect );
  //  m_ctrlToolTip.Create( this );
  //  m_ctrlToolTip.AddTool( this, m_strURL, rect, TOOLTIP_ID );

  CStatic::PreSubclassWindow();
}

/////////////////////////////////////////////////////////////////////////////
// CHyperLink operations

void CHyperLink::SetURL(CString str_url) {
  url_ = str_url;
  PositionWindow();
  //    m_ctrlToolTip.UpdateTipText( strURL, this, TOOLTIP_ID );
}

// Move and resize the window so that the window is the same size
// as the hyperlink text. This stops the hyperlink cursor being active
// when it is not directly over the text. If the text is left justified
// then the window is merely shrunk, but if it is centred or right
// justified then the window will have to be moved as well.
//
// Suggested by Pål K. Tønder

void CHyperLink::PositionWindow() {
  if (!adjust_to_fit_)
    return;

  // Get the current window position
  CRect rect;
  GetWindowRect(rect);

  CWnd* parent_window = GetParent();
  if (parent_window)
    parent_window->ScreenToClient(rect);

  // Get the size of the window text
  CString str_wnd_text;
  GetWindowText(str_wnd_text);

  CDC* device_context = GetDC();
  CSize extent = device_context->GetTextExtent(str_wnd_text);
  ReleaseDC(device_context);

  // Get the text justification via the window style
  DWORD dw_style = GetStyle();

  // Recalc the window size and position based on the text justification
  if (dw_style & SS_CENTERIMAGE) {
    rect.DeflateRect(0, (rect.Height() - extent.cy) / 2);
  } else {
    rect.bottom = rect.top + extent.cy;
  }

  if (dw_style & SS_CENTER) {
    rect.DeflateRect((rect.Width() - extent.cx) / 2, 0);
  } else {
    if (dw_style & SS_RIGHT) {
      rect.left = rect.right - extent.cx;
    } else  // SS_LEFT = 0, so we can't test for it explicitly
    {
      rect.right = rect.left + extent.cx;
    }
  }
  // Move the window
  SetWindowPos(NULL, rect.left, rect.top, rect.Width(), rect.Height(), SWP_NOZORDER);
}

void CHyperLink::OnClicked() {
  INT_PTR result = reinterpret_cast<INT_PTR>(GotoURL(url_, SW_SHOW));
  visited_ = (result > HINSTANCE_ERROR);
  if (!visited_) {
    MessageBeep(MB_ICONEXCLAMATION);  // Unable to follow link
  } else {
    visited_ = TRUE;
    Invalidate();
  }
}

HINSTANCE CHyperLink::GotoURL(LPCWSTR url, int showcmd) {
  HINSTANCE result = ShellExecute(NULL, _T( "open" ), url, NULL, NULL, showcmd);
  return result;
}
