// Document modified at : Monday, April 12, 2004 03:40:06 AM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"

#include "CButtonST.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

CButtonST::CButtonST() {
  mouse_on_button_ = FALSE;

  icon_in_ = NULL;
  icon_gray_ = NULL;
  icon_width_ = 0;
  icon_height_ = 0;

  // By default the button is not the default button
  is_default_ = FALSE;

  color_bg_ = GetSysColor(COLOR_BTNFACE);
  color_fg_ = GetSysColor(COLOR_BTNTEXT);

}  // End of CButtonST

CButtonST::~CButtonST() {
  DeleteIcon();
}


BEGIN_MESSAGE_MAP(CButtonST, CButton)
//{{AFX_MSG_MAP( CButtonST )
ON_WM_CAPTURECHANGED()
ON_WM_KILLFOCUS()
ON_WM_MOUSEMOVE()
//}}AFX_MSG_MAP
END_MESSAGE_MAP()

void CButtonST::SetIcon(int n_icon_in_id) {

  // Set icon when the mouse is IN the button
  icon_in_ = (HICON)::LoadImage(AfxGetInstanceHandle(), MAKEINTRESOURCE(n_icon_in_id), IMAGE_ICON, 0, 0, 0);
  //	m_hBmpIn = ( HBITMAP )::LoadImage( AfxGetInstanceHandle() , MAKEINTRESOURCE( nIconInId ), IMAGE_BITMAP, 32, 32, LR_CREATEDIBSECTION
  //);

  // Set icon when the mouse is OUT the button
  ICONINFO icon_index;
  // Get icon dimension
  memset(&icon_index, 0, sizeof(ICONINFO));
  GetIconInfo(icon_in_, &icon_index);
  icon_width_ = (BYTE)(icon_index.xHotspot * 2);
  icon_height_ = (BYTE)(icon_index.yHotspot * 2);
  RedrawWindow();
  DeleteObject(icon_index.hbmColor);
  DeleteObject(icon_index.hbmMask);
  icon_gray_ = CreateGrayscaleIcon(icon_in_);
}  // End of SetIcon

void CButtonST::DeleteIcon() {
  if (icon_in_ != NULL) {
    DestroyIcon(icon_in_);
  }
  icon_in_ = NULL;
  if (icon_gray_ != NULL) {
    DestroyIcon(icon_gray_);
  }
  icon_gray_ = NULL;

  icon_width_ = 0;
  icon_height_ = 0;
}

void CButtonST::OnMouseMove(UINT flags, CPoint point) {
  CWnd* window;         // Finestra attiva
  CWnd* parent_window;  // Finestra che contiene il bottone

  CButton::OnMouseMove(flags, point);

  // If the mouse enter the button with the left button pressed
  // then do nothing
  if (flags & MK_LBUTTON && mouse_on_button_ == FALSE)
    return;

  // If our button is not flat then do nothing

  window = GetActiveWindow();
  parent_window = GetOwner();

  if ((GetCapture() != this) && (window != NULL && parent_window != NULL)) {
    mouse_on_button_ = TRUE;
    SetCapture();
    Invalidate();
  } else {
    POINT p2 = point;
    ClientToScreen(&p2);
    CWnd* wnd_under_mouse = WindowFromPoint(p2);
    if (wnd_under_mouse != this) {
      // Redraw only if mouse goes out
      if (mouse_on_button_) {
        mouse_on_button_ = FALSE;
        Invalidate();
      }
      // If user is NOT pressing left button then release capture!
      if (!(flags & MK_LBUTTON)) {
        ReleaseCapture();
      }
    }
  }
}  // End of OnMouseMove

void CButtonST::OnKillFocus(CWnd* new_window) {
  CButton::OnKillFocus(new_window);

  if (mouse_on_button_ == TRUE) {
    mouse_on_button_ = FALSE;
    Invalidate();
  }
}  // End of OnKillFocus

void CButtonST::OnCaptureChanged(CWnd* window) {
  if (mouse_on_button_ == TRUE) {
    ReleaseCapture();
    Invalidate();
  }

  // Call base message handler
  CButton::OnCaptureChanged(window);
}  // End of OnCaptureChanged

void CButtonST::DrawItem(LPDRAWITEMSTRUCT lp_dis) {
  CDC* pdraw_dc = CDC::FromHandle(lp_dis->hDC);
  CEMemDC mem_dc(pdraw_dc);
  CDC* device_context = &mem_dc;

  CPen* p_old_pen;
  BOOL b_is_pressed = (lp_dis->itemState & ODS_SELECTED);
  BOOL b_is_disabled = (lp_dis->itemState & ODS_DISABLED);

  CRect item_rect = lp_dis->rcItem;


  // Prepare draw... paint button's area with background color
  //	COLORREF bgColor;
  //	bgColor = m_crColorBg;

  CBrush br(color_bg_);
  device_context->FillRect(&item_rect, &br);

  // Draw pressed button
  if (b_is_pressed) {
    CPen pen_btn_hi_light(PS_SOLID, 0, GetSysColor(COLOR_BTNHILIGHT));  // Bianco
    CPen pen_btn_shadow(PS_SOLID, 0, GetSysColor(COLOR_BTNSHADOW));     // Grigio scuro
    // Disegno i bordi a sinistra e in alto
    // Dark gray line
    p_old_pen = device_context->SelectObject(&pen_btn_shadow);
    device_context->MoveTo(item_rect.left, item_rect.bottom - 1);
    device_context->LineTo(item_rect.left, item_rect.top);
    device_context->LineTo(item_rect.right, item_rect.top);
    // Disegno i bordi a destra e in basso
    // White line
    device_context->SelectObject(pen_btn_hi_light);
    device_context->MoveTo(item_rect.left, item_rect.bottom - 1);
    device_context->LineTo(item_rect.right - 1, item_rect.bottom - 1);
    device_context->LineTo(item_rect.right - 1, item_rect.top - 1);
    //
    device_context->SelectObject(p_old_pen);
  } else  // ...else draw non pressed button
  {
    CPen pen_btn_hi_light(PS_SOLID, 0, GetSysColor(COLOR_BTNHILIGHT));  // White
    CPen pen3_d_light(PS_SOLID, 0, GetSysColor(COLOR_3DLIGHT));         // Light gray
    CPen pen_btn_shadow(PS_SOLID, 0, GetSysColor(COLOR_BTNSHADOW));     // Dark gray
    CPen pen3_ddk_shadow(PS_SOLID, 0, GetSysColor(COLOR_3DDKSHADOW));   // Black

    if (mouse_on_button_) {
      // Disegno i bordi a sinistra e in alto
      // White line
      p_old_pen = device_context->SelectObject(&pen_btn_hi_light);
      device_context->MoveTo(item_rect.left, item_rect.bottom - 1);
      device_context->LineTo(item_rect.left, item_rect.top);
      device_context->LineTo(item_rect.right, item_rect.top);
      // Disegno i bordi a destra e in basso
      // Dark gray line
      device_context->SelectObject(pen_btn_shadow);
      device_context->MoveTo(item_rect.left, item_rect.bottom - 1);
      device_context->LineTo(item_rect.right - 1, item_rect.bottom - 1);
      device_context->LineTo(item_rect.right - 1, item_rect.top - 1);
      //
      device_context->SelectObject(p_old_pen);
    }
  }

  // Read the button's title
  CString s_title;
  GetWindowText(s_title);

  CRect caption_rect = lp_dis->rcItem;

  // Draw the icon
  if (icon_in_ != NULL) {
    DrawTheIcon(device_context, &s_title, &lp_dis->rcItem, &caption_rect, b_is_pressed, b_is_disabled);
  }

  if (b_is_pressed) {
    caption_rect.OffsetRect(1, 1);
  }

  // Get dialog's font
  CFont* p_current_font = GetFont();
  CFont* p_old_font = device_context->SelectObject(p_current_font);

  device_context->SetTextColor(color_fg_);
  device_context->SetBkColor(color_bg_);

  // Center text
  CRect center_rect = caption_rect;
  device_context->DrawText(s_title, -1, caption_rect, DT_SINGLELINE | DT_CALCRECT);
  caption_rect.OffsetRect((center_rect.Width() - caption_rect.Width()) / 2, (center_rect.Height() - caption_rect.Height()) / 2);

  device_context->SetBkMode(TRANSPARENT);
  device_context->DrawState(
      caption_rect.TopLeft(), caption_rect.Size(), (LPCWSTR)s_title, (b_is_disabled ? DSS_DISABLED : DSS_NORMAL), TRUE, 0, (CBrush*)NULL);
  device_context->SelectObject(p_old_font);
}

void CButtonST::DrawTheIcon(CDC* device_context, CString* title, RECT* rc_item, CRect* caption_rect, BOOL is_pressed, BOOL is_disabled) {
  CRect icon_rect = rc_item;

  if (title->IsEmpty()) {
    // Center the icon horizontally
    icon_rect.left += ((icon_rect.Width() - icon_width_) / 2);
  } else {
    // L'icona deve vedersi subito dentro il focus rect
    icon_rect.left += 3;
    caption_rect->left += icon_width_ + 3;
  }
  // Center the icon vertically
  icon_rect.top += ((icon_rect.Height() - icon_height_) / 2);

  // If button is pressed then press the icon also
  if (is_pressed)
    icon_rect.OffsetRect(1, 1);
  // Ole'!
  // pDC->DrawState( iconRect.TopLeft(), iconRect.Size(), m_hIconIn , ( IsDisabled ? DSS_DISABLED : DSS_NORMAL ), ( CBrush* )NULL );
  ///	CPalette l_mfcPalette;
  // l_mfcPalette.CreateHalftonePalette( pDC );
  //	CPalette* lp_mfcPalette = pDC->SelectPalette( &l_mfcPalette , FALSE );
  // UINT l_uintCnt = pDC->RealizePalette();
  //	pDC->SetStretchBltMode( HALFTONE );
  device_context->DrawState(icon_rect.TopLeft(), icon_rect.Size(), (is_disabled ? icon_gray_ : icon_in_), DSS_NORMAL, (CBrush*)NULL);
  //	pDC->SelectPalette( lp_mfcPalette, FALSE );

}  // End of DrawTheIcon

void CButtonST::PreSubclassWindow() {
  UINT n_bs;
  n_bs = GetButtonStyle();
  // Check if this is the default button
  if (n_bs & BS_DEFPUSHBUTTON)
    is_default_ = TRUE;
  // Add BS_OWNERDRAW style
  SetButtonStyle(n_bs | BS_OWNERDRAW);
  CButton::PreSubclassWindow();
}  // End of PreSubclassWindow

LRESULT CButtonST::DefWindowProc(UINT message, WPARAM wParam, LPARAM lParam) {
  if (message == WM_LBUTTONDBLCLK) {
    message = WM_LBUTTONDOWN;
  }
  return CButton::DefWindowProc(message, wParam, lParam);
}  // End of DefWindowProc

// This function creates a grayscale icon starting from a given icon.
// The resulting icon will have the same size of the original one.
//
// Parameters:
//      [IN]    hIcon
//              Handle to the original icon.
//
// Return value:
//      If the function succeeds, the return value is the handle to
//      the newly created grayscale icon.
//      If the function fails, the return value is NULL.
//
HICON CButtonST::CreateGrayscaleIcon(HICON h_icon) {
  HICON h_gray_icon = NULL;
  HDC h_main_dc = NULL, h_mem_dc1 = NULL, h_mem_dc2 = NULL;
  BITMAP bmp;
  HBITMAP h_old_bmp1 = NULL, h_old_bmp2 = NULL;
  ICONINFO cs_ii, cs_gray_ii;

  if (::GetIconInfo(h_icon, &cs_ii)) {
    h_main_dc = ::GetDC(NULL);
    h_mem_dc1 = ::CreateCompatibleDC(h_main_dc);
    h_mem_dc2 = ::CreateCompatibleDC(h_main_dc);
    if (h_main_dc != NULL && h_mem_dc1 != NULL && h_mem_dc2 != NULL) {
      if (::GetObject(cs_ii.hbmColor, sizeof(BITMAP), &bmp)) {
        DWORD dw_width = cs_ii.xHotspot * 2;
        DWORD dw_height = cs_ii.yHotspot * 2;

        cs_gray_ii.hbmColor = ::CreateBitmap(dw_width, dw_height, bmp.bmPlanes, bmp.bmBitsPixel, NULL);
        if (cs_gray_ii.hbmColor) {
          h_old_bmp1 = (HBITMAP)::SelectObject(h_mem_dc1, cs_ii.hbmColor);
          h_old_bmp2 = (HBITMAP)::SelectObject(h_mem_dc2, cs_gray_ii.hbmColor);

          DWORD dw_loop_y = 0, dw_loop_x = 0;
          COLORREF cr_pixel = 0;
          BYTE by_new_pixel = 0;

          for (dw_loop_y = 0; dw_loop_y < dw_height; dw_loop_y++) {
            for (dw_loop_x = 0; dw_loop_x < dw_width; dw_loop_x++) {
              cr_pixel = ::GetPixel(h_mem_dc1, dw_loop_x, dw_loop_y);
              by_new_pixel = (BYTE)((GetRValue(cr_pixel) * 0.299) + (GetGValue(cr_pixel) * 0.587) + (GetBValue(cr_pixel) * 0.114));
              ::SetPixel(h_mem_dc2, dw_loop_x, dw_loop_y, RGB(by_new_pixel, by_new_pixel, by_new_pixel));
            }  // for
          }  // for

          ::SelectObject(h_mem_dc1, h_old_bmp1);
          ::SelectObject(h_mem_dc2, h_old_bmp2);

          cs_gray_ii.hbmMask = cs_ii.hbmMask;

          cs_gray_ii.fIcon = TRUE;
          h_gray_icon = ::CreateIconIndirect(&cs_gray_ii);
        }  // if

        ::DeleteObject(cs_gray_ii.hbmColor);
        //::DeleteObject( csGrayII.hbmMask );
      }  // if

      ::DeleteObject(cs_ii.hbmColor);
      ::DeleteObject(cs_ii.hbmMask);
      ::DeleteDC(h_mem_dc1);
      ::DeleteDC(h_mem_dc2);
      ::ReleaseDC(NULL, h_main_dc);
    }
  }
  return h_gray_icon;
}  // End of CreateGrayscaleIcon
