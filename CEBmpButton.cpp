// Document modified at : Friday, November 15, 2002 04:05:28 AM , by user : Pavel Sokolov , from computer : CREA7OR
// CEBmpButton.cpp : implementation file
#include "stdafx.h"
#include "resource.h"
#include "CEBmpButton.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

CEBmpButton::CEBmpButton()
{
  m_MouseOnButton = FALSE;

  m_hIconIn = NULL;
  m_hIconGray = NULL;
  m_cxIcon = 0;
  m_cyIcon = 0;

  // By default the button is not the default button
  m_boolIsDefault = FALSE;

  m_crColorBg = GetSysColor( COLOR_BTNFACE );
  m_crColorFg = GetSysColor( COLOR_BTNTEXT );
}

CEBmpButton::~CEBmpButton()
{
  DeleteIcon();
}


BEGIN_MESSAGE_MAP( CEBmpButton, CButton )
  //{{AFX_MSG_MAP(CEBmpButton)
  ON_WM_CAPTURECHANGED()
  ON_WM_KILLFOCUS()
  ON_WM_MOUSEMOVE()
  //}}AFX_MSG_MAP
END_MESSAGE_MAP()

void CEBmpButton::SetIcon( int nIconInId )
{
  // Set icon when the mouse is IN the button
  m_hIconIn = ( HICON )::LoadImage( AfxGetInstanceHandle(), MAKEINTRESOURCE( nIconInId ), IMAGE_ICON, 0, 0, 0 );
  m_hBmpIn = ( HBITMAP )::LoadImage( AfxGetInstanceHandle(), MAKEINTRESOURCE( nIconInId ), IMAGE_BITMAP, 32, 32, LR_CREATEDIBSECTION );

  // Set icon when the mouse is OUT the button
  ICONINFO l_iIi;
  // Get icon dimension
  memset( &l_iIi, 0, sizeof( ICONINFO ));
  GetIconInfo( m_hIconIn, &l_iIi );
  m_cxIcon = ( BYTE )( l_iIi.xHotspot * 2 );
  m_cyIcon = ( BYTE )( l_iIi.yHotspot * 2 );
  RedrawWindow();
  DeleteObject( l_iIi.hbmColor );
  DeleteObject( l_iIi.hbmMask );
  m_hIconGray = CreateGrayscaleIcon( m_hIconIn );
} // End of SetIcon

void CEBmpButton::DeleteIcon()
{
  if ( m_hIconIn != NULL )
  {
    DestroyIcon( m_hIconIn );
  }
  m_hIconIn = NULL;
  if ( m_hIconGray != NULL )
  {
    DestroyIcon( m_hIconGray );
  }
  m_hIconGray = NULL;

  m_cxIcon = 0;
  m_cyIcon = 0;
}

void CEBmpButton::OnMouseMove( UINT nFlags, CPoint point )
{
  CWnd* pWnd;  // Finestra attiva
  CWnd* pParent; // Finestra che contiene il bottone

  CButton::OnMouseMove( nFlags, point );

  // If the mouse enter the button with the left button pressed
  // then do nothing
  if ( nFlags & MK_LBUTTON && m_MouseOnButton == FALSE ) return;

  // If our button is not flat then do nothing

  pWnd = GetActiveWindow();
  pParent = GetOwner();

  if (( GetCapture() != this ) && ( pWnd != NULL && pParent != NULL ))
  {
    m_MouseOnButton = TRUE;
    SetCapture();
    Invalidate();
  }
  else
  {
    POINT p2 = point;
    ClientToScreen( &p2 );
    CWnd* wndUnderMouse = WindowFromPoint( p2 );
    if ( wndUnderMouse != this )
    {
      // Redraw only if mouse goes out
      if ( m_MouseOnButton )
      {
        m_MouseOnButton = FALSE;
        Invalidate();
      }
      // If user is NOT pressing left button then release capture!
      if ( !( nFlags & MK_LBUTTON ))
      {
        ReleaseCapture();
      }
    }
  }
} // End of OnMouseMove

void CEBmpButton::OnKillFocus( CWnd * pNewWnd )
{
  CButton::OnKillFocus( pNewWnd );

  if ( m_MouseOnButton == TRUE )
  {
    m_MouseOnButton = FALSE;
    Invalidate();
  }
} // End of OnKillFocus


void CEBmpButton::OnCaptureChanged( CWnd *pWnd )
{
  if ( m_MouseOnButton == TRUE )
  {
    ReleaseCapture();
    Invalidate();
  }

  // Call base message handler
  CButton::OnCaptureChanged( pWnd );
} // End of OnCaptureChanged


void CEBmpButton::DrawItem( LPDRAWITEMSTRUCT lpDIS )
{
  CDC  *pdrawDC = CDC::FromHandle( lpDIS->hDC );
  CMemDC memDC( pdrawDC );
  CDC  *pDC = &memDC;

  CPen *pOldPen;
  BOOL bIsPressed = ( lpDIS->itemState & ODS_SELECTED );
  BOOL bIsDisabled = ( lpDIS->itemState & ODS_DISABLED );

  CRect itemRect = lpDIS->rcItem;


  // Prepare draw... paint button's area with background color
//	COLORREF bgColor;
//	bgColor = m_crColorBg;

  CBrush br( m_crColorBg );
  pDC->FillRect( &itemRect, &br );

  // Draw pressed button
  if ( bIsPressed )
  {
    CPen penBtnHiLight( PS_SOLID, 0, GetSysColor( COLOR_BTNHILIGHT )); // Bianco
    CPen penBtnShadow( PS_SOLID, 0, GetSysColor( COLOR_BTNSHADOW ));	// Grigio scuro
    // Disegno i bordi a sinistra e in alto
    // Dark gray line
    pOldPen = pDC->SelectObject( &penBtnShadow );
    pDC->MoveTo( itemRect.left, itemRect.bottom - 1 );
    pDC->LineTo( itemRect.left, itemRect.top );
    pDC->LineTo( itemRect.right, itemRect.top );
    // Disegno i bordi a destra e in basso
    // White line
    pDC->SelectObject( penBtnHiLight );
    pDC->MoveTo( itemRect.left, itemRect.bottom - 1 );
    pDC->LineTo( itemRect.right - 1, itemRect.bottom - 1 );
    pDC->LineTo( itemRect.right - 1, itemRect.top - 1 );
    //
    pDC->SelectObject( pOldPen );
  }
  else // ...else draw non pressed button
  {
    CPen penBtnHiLight( PS_SOLID, 0, GetSysColor( COLOR_BTNHILIGHT )); // White
    CPen pen3DLight( PS_SOLID, 0, GetSysColor( COLOR_3DLIGHT ));	   // Light gray
    CPen penBtnShadow( PS_SOLID, 0, GetSysColor( COLOR_BTNSHADOW ));   // Dark gray
    CPen pen3DDKShadow( PS_SOLID, 0, GetSysColor( COLOR_3DDKSHADOW )); // Black

    if ( m_MouseOnButton )
    {
      // Disegno i bordi a sinistra e in alto
      // White line
      pOldPen = pDC->SelectObject( &penBtnHiLight );
      pDC->MoveTo( itemRect.left, itemRect.bottom - 1 );
      pDC->LineTo( itemRect.left, itemRect.top );
      pDC->LineTo( itemRect.right, itemRect.top );
      // Disegno i bordi a destra e in basso
      // Dark gray line
      pDC->SelectObject( penBtnShadow );
      pDC->MoveTo( itemRect.left, itemRect.bottom - 1 );
      pDC->LineTo( itemRect.right - 1, itemRect.bottom - 1 );
      pDC->LineTo( itemRect.right - 1, itemRect.top - 1 );
      //
      pDC->SelectObject( pOldPen );
    }
  }

  // Read the button's title
  CString sTitle;
  GetWindowText( sTitle );

  CRect captionRect = lpDIS->rcItem;

  // Draw the icon
  if ( m_hIconIn != NULL )
  {
    DrawTheIcon( pDC, &sTitle, &lpDIS->rcItem, &captionRect, bIsPressed, bIsDisabled );
  }

  if ( bIsPressed )
  {
    captionRect.OffsetRect( 1, 1 );
  }

  // Get dialog's font
  CFont *pCurrentFont = GetFont();
  CFont *pOldFont = pDC->SelectObject( pCurrentFont );

  pDC->SetTextColor( m_crColorFg );
  pDC->SetBkColor( m_crColorBg );

  // Center text
  CRect centerRect = captionRect;
  pDC->DrawText( sTitle, -1, captionRect, DT_SINGLELINE | DT_CALCRECT );
  captionRect.OffsetRect(( centerRect.Width() - captionRect.Width()) / 2, ( centerRect.Height() - captionRect.Height()) / 2 );

  pDC->SetBkMode( TRANSPARENT );
  pDC->DrawState( captionRect.TopLeft(), captionRect.Size(), ( LPCTSTR )sTitle, ( bIsDisabled ? DSS_DISABLED : DSS_NORMAL ), TRUE, 0, ( CBrush* )NULL );
  pDC->SelectObject( pOldFont );

}

void CEBmpButton::DrawTheIcon( CDC* pDC, CString* title, RECT* rcItem, CRect* captionRect, BOOL IsPressed, BOOL IsDisabled )
{
  CRect iconRect = rcItem;

  if ( title->IsEmpty())
  {
    // Center the icon horizontally
    iconRect.left += (( iconRect.Width() - m_cxIcon ) / 2 );
  }
  else
  {
    // L'icona deve vedersi subito dentro il focus rect
    iconRect.left += 3;
    captionRect->left += m_cxIcon + 3;
  }
  // Center the icon vertically
  iconRect.top += (( iconRect.Height() - m_cyIcon ) / 2 );

  // If button is pressed then press the icon also
  if ( IsPressed ) iconRect.OffsetRect( 1, 1 );
  // Ole'!
  //pDC->DrawState( iconRect.TopLeft(), iconRect.Size(), m_hIconIn , ( IsDisabled ? DSS_DISABLED : DSS_NORMAL ), ( CBrush* )NULL );
///	CPalette l_mfcPalette;
  //l_mfcPalette.CreateHalftonePalette( pDC );
//	CPalette* lp_mfcPalette = pDC->SelectPalette( &l_mfcPalette , FALSE );
  //UINT l_uintCnt = pDC->RealizePalette();
//	pDC->SetStretchBltMode( HALFTONE );
  pDC->DrawState( iconRect.TopLeft(), iconRect.Size(), ( IsDisabled ? m_hIconGray : m_hIconIn ), DSS_NORMAL, ( CBrush* )NULL );
  //	pDC->SelectPalette( lp_mfcPalette, FALSE );

} // End of DrawTheIcon


void CEBmpButton::PreSubclassWindow()
{
  UINT nBS;
  nBS = GetButtonStyle();
  // Check if this is the default button
  if ( nBS & BS_DEFPUSHBUTTON ) m_boolIsDefault = TRUE;
  // Add BS_OWNERDRAW style
  SetButtonStyle( nBS | BS_OWNERDRAW );
  CButton::PreSubclassWindow();
} // End of PreSubclassWindow

LRESULT CEBmpButton::DefWindowProc( UINT message, WPARAM wParam, LPARAM lParam )
{
  if ( message == WM_LBUTTONDBLCLK )
  {
    message = WM_LBUTTONDOWN;
  }
  return CButton::DefWindowProc( message, wParam, lParam );
} // End of DefWindowProc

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
HICON CEBmpButton::CreateGrayscaleIcon( HICON hIcon )
{
  HICON       hGrayIcon = NULL;
  HDC         hMainDC = NULL, hMemDC1 = NULL, hMemDC2 = NULL;
  BITMAP      bmp;
  HBITMAP     hOldBmp1 = NULL, hOldBmp2 = NULL;
  ICONINFO    csII, csGrayII;
  BOOL        bRetValue = FALSE;

  bRetValue = ::GetIconInfo( hIcon, &csII );
  if ( bRetValue == FALSE ) return NULL;

  hMainDC = ::GetDC( NULL );
  hMemDC1 = ::CreateCompatibleDC( hMainDC );
  hMemDC2 = ::CreateCompatibleDC( hMainDC );
  if ( hMainDC == NULL || hMemDC1 == NULL || hMemDC2 == NULL ) return NULL;

  if ( ::GetObject( csII.hbmColor, sizeof( BITMAP ), &bmp ))
  {
    DWORD   dwWidth = csII.xHotspot * 2;
    DWORD   dwHeight = csII.yHotspot * 2;

    csGrayII.hbmColor = ::CreateBitmap( dwWidth, dwHeight, bmp.bmPlanes,
                                        bmp.bmBitsPixel, NULL );
    if ( csGrayII.hbmColor )
    {
      hOldBmp1 = ( HBITMAP )::SelectObject( hMemDC1, csII.hbmColor );
      hOldBmp2 = ( HBITMAP )::SelectObject( hMemDC2, csGrayII.hbmColor );

      //::BitBlt( hMemDC2, 0, 0, dwWidth, dwHeight, hMemDC1, 0, 0,
      //         SRCCOPY );

      DWORD    dwLoopY = 0, dwLoopX = 0;
      COLORREF crPixel = 0;
      BYTE     byNewPixel = 0;

      for ( dwLoopY = 0; dwLoopY < dwHeight; dwLoopY++ )
      {
        for ( dwLoopX = 0; dwLoopX < dwWidth; dwLoopX++ )
        {
          crPixel = ::GetPixel( hMemDC1, dwLoopX, dwLoopY );
          byNewPixel = ( BYTE )(( GetRValue( crPixel ) * 0.299 ) + ( GetGValue( crPixel ) * 0.587 ) + ( GetBValue( crPixel ) * 0.114 ));
          if ( crPixel ) ::SetPixel( hMemDC2, dwLoopX, dwLoopY, RGB( byNewPixel, byNewPixel, byNewPixel ));
        } // for
      } // for

      ::SelectObject( hMemDC1, hOldBmp1 );
      ::SelectObject( hMemDC2, hOldBmp2 );

      csGrayII.hbmMask = csII.hbmMask;

      csGrayII.fIcon = TRUE;
      hGrayIcon = ::CreateIconIndirect( &csGrayII );
    } // if

    ::DeleteObject( csGrayII.hbmColor );
    //::DeleteObject( csGrayII.hbmMask );
  } // if

  ::DeleteObject( csII.hbmColor );
  ::DeleteObject( csII.hbmMask );
  ::DeleteDC( hMemDC1 );
  ::DeleteDC( hMemDC2 );
  ::ReleaseDC( NULL, hMainDC );

  return hGrayIcon;
} // End of CreateGrayscaleIcon
