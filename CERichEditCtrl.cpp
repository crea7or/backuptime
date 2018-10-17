// Document modified at : Sunday, March 21, 2010 4:31:24 AM , by user : Pavel Sokolov , from computer : CREA7OR
#include "StdAfx.h"
#include "CERichEditCtrl.h"
//#include "CEImageDataObject.h"
//#include "CEnBitmap.h"


#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

_AFX_RICHEDITEX_STATE::_AFX_RICHEDITEX_STATE()
{
  m_hInstRichEdit20 = NULL;
}

_AFX_RICHEDITEX_STATE::~_AFX_RICHEDITEX_STATE()
{
  if ( m_hInstRichEdit20 != NULL )
  {
    ::FreeLibrary( m_hInstRichEdit20 );
  }
}

_AFX_RICHEDITEX_STATE _afxRichEditStateEx;

BOOL PASCAL AfxInitRichEditEx()
{
  if ( !::AfxInitRichEdit())
  {
    return FALSE;
  }

  _AFX_RICHEDITEX_STATE* l_pState = &_afxRichEditStateEx;

  if ( l_pState->m_hInstRichEdit20 == NULL )
  {
    l_pState->m_hInstRichEdit20 = LoadLibrary( _T( "RICHED20.DLL" ));
  }

  return l_pState->m_hInstRichEdit20 != NULL;
}

CERichEditCtrl::CERichEditCtrl()
{}

CERichEditCtrl::~CERichEditCtrl()
{}

BEGIN_MESSAGE_MAP( CERichEditCtrl, CRichEditCtrl )
  //{{AFX_MSG_MAP( CERichEditCtrl )
  //}}AFX_MSG_MAP
END_MESSAGE_MAP()

BOOL CERichEditCtrl::Create( DWORD 	in_dwStyle, const RECT& in_rcRect, CWnd* in_pParentWnd, UINT 	in_nID )
{
  if ( !::AfxInitRichEditEx())
  {
    return FALSE;
  }
  CWnd* l_pWnd = this;

  return l_pWnd->Create( _T( "RichEdit20W" ), NULL, in_dwStyle, in_rcRect, in_pParentWnd, in_nID );
}

BOOL CERichEditCtrl::CreateEx( DWORD dwExStyle, DWORD dwStyle, const RECT& rect, CWnd* pParentWnd, UINT nID )
{
  if ( !::AfxInitRichEditEx())
  {
    return FALSE;
  }
  CWnd* l_pWnd = this;

  return l_pWnd->CreateEx( dwExStyle, _T( "RichEdit20W" ), NULL, dwStyle, rect, pParentWnd, nID );
}

BOOL CERichEditCtrl::AutoURLDetect( BOOL in_fEnable )
{
  ASSERT( ::IsWindow( m_hWnd ));
  return ( BOOL )::SendMessage( m_hWnd, EM_AUTOURLDETECT, in_fEnable, 0 );
}

void CERichEditCtrl::PasteFromClipboard()
{
  if ( IsClipboardFormatAvailable( ::RegisterClipboardFormat( CF_RTF )))
  {
    PasteSpecial( ::RegisterClipboardFormat( CF_RTF ));
  }
  else if ( IsClipboardFormatAvailable( CF_TEXT ))
  {
    PasteSpecial( CF_TEXT );
  }
  else if ( IsClipboardFormatAvailable( CF_BITMAP ))
  {
    PasteSpecial( CF_BITMAP );
    //InsertBitmapFromClipboard();
  }
  else if ( IsClipboardFormatAvailable( CF_TIFF ))
  {
    PasteSpecial( CF_TIFF );
  }
  else if ( IsClipboardFormatAvailable( CF_UNICODETEXT ))
  {
    PasteSpecial( CF_UNICODETEXT );
  }
}

void CERichEditCtrl::CopyToClipboard()
{
  BOOL l_boolResult = OpenClipboard();
  if ( l_boolResult )
  {
    // Remove the current Clipboard contents
    l_boolResult = EmptyClipboard();
    if ( l_boolResult == TRUE )
    {
      // Allocate a global memory object for the text.
      LPTSTR  lp_strCopy;
      HGLOBAL m_hglbCopy;
      CERichEditMemoryStorage l_ceRichStorageTxt( NULL, 0, CERichEditMemoryStorage::enModeStreamOut );
      StreamOut( SF_TEXT | SFF_SELECTION, l_ceRichStorageTxt );
      if ( l_ceRichStorageTxt.GetBufferSize() > 0 )
      {
        m_hglbCopy = GlobalAlloc( GMEM_MOVEABLE, l_ceRichStorageTxt.GetBufferSize() + 1 );
        if ( m_hglbCopy == NULL )
        {
          l_boolResult = FALSE;
        }
        else
        {
          l_boolResult = TRUE;
        }
        if ( l_boolResult )
        {
          // Lock the handle and copy the text to the buffer.
          lp_strCopy = LPTSTR( GlobalLock( m_hglbCopy ));
          memcpy( lp_strCopy, l_ceRichStorageTxt.GetBuffer(), l_ceRichStorageTxt.GetBufferSize());
          lp_strCopy[ l_ceRichStorageTxt.GetBufferSize() ] = ( TCHAR )0;    // null character
          GlobalUnlock( m_hglbCopy );

          // Place the handle on the clipboard.
          // For the appropriate data formats...
          if ( ::SetClipboardData( CF_TEXT, m_hglbCopy ) == NULL )
          {
            GlobalFree( m_hglbCopy );
          }
        }
      }

      CERichEditMemoryStorage l_ceRichStorage( NULL, 0, CERichEditMemoryStorage::enModeStreamOut );
      StreamOut( SF_RTF | SFF_SELECTION, l_ceRichStorage );
      if ( l_ceRichStorage.GetBufferSize() > 0 )
      {
        m_hglbCopy = GlobalAlloc( GMEM_MOVEABLE, l_ceRichStorage.GetBufferSize());
        if ( m_hglbCopy == NULL )
        {
          l_boolResult = FALSE;
        }
        else
        {
          l_boolResult = TRUE;
        }
        if ( l_boolResult )
        {
          // Lock the handle and copy the text to the buffer.
          lp_strCopy = LPTSTR( GlobalLock( m_hglbCopy ));
          memcpy( lp_strCopy, l_ceRichStorage.GetBuffer(), l_ceRichStorage.GetBufferSize());
          GlobalUnlock( m_hglbCopy );
          // Place the handle on the clipboard.
          // For the appropriate data formats...
          if ( ::SetClipboardData( ::RegisterClipboardFormat( CF_RTF ), m_hglbCopy ) == NULL )
          {
            GlobalFree( m_hglbCopy );
          }
        }
      }
    }
    CloseClipboard();
  }
}

static TCHAR hex_text[ 17 ] = { _T( "0123456789ABCDEF" ) };

int CERichEditCtrl::IsBold()
{
  CHARFORMAT cf;
  cf.cbSize = sizeof( CHARFORMAT );
  cf.dwMask = CFM_BOLD;

  DWORD dwSelMask = GetSelectionCharFormat( cf );
  bool bConsistent = false; // BOLD inconsistent over the whole Selection
  if ( dwSelMask & CFM_BOLD )// BOLD consistent over the whole Selection?
  {
    bConsistent = true;
  }
  if ( !bConsistent )
  {
    return ( -1 ); // Set Button to indeterminate
  }
  if ( cf.dwEffects & CFE_BOLD )
  {
    return( 1 );	 // Set Button to checked
  }
  return 0;	   // Set Button to unchecked
}

int CERichEditCtrl::IsItalic()
{
  CHARFORMAT cf;
  cf.cbSize = sizeof( CHARFORMAT );
  cf.dwMask = CFM_ITALIC;

  DWORD dwSelMask = GetSelectionCharFormat( cf );
  bool bConsistent = false;	// ITALIC inconsistent over the whole Selection
  if ( dwSelMask & CFM_ITALIC )// ITALIC consistent over the whole Selection?
  {
    bConsistent = true;
  }
  if ( !bConsistent )
  {
    return ( -1 ); // Set Button to indeterminate
  }
  if ( cf.dwEffects & CFE_ITALIC )
  {
    return( 1 );	 // Set Button to checked
  }
  return 0;	   // Set Button to unchecked
}

int CERichEditCtrl::IsUnderlined()
{
  CHARFORMAT cf;
  cf.cbSize = sizeof( CHARFORMAT );
  cf.dwMask = CFM_UNDERLINE;

  DWORD dwSelMask = GetSelectionCharFormat( cf );
  bool bConsistent = false;	 // UNDERLINE inconsistent over the whole Selection
  if ( dwSelMask & CFM_UNDERLINE )// UNDERLINE consistent over the whole Selection?
  {
    bConsistent = true;
  }
  if ( !bConsistent )
  {
    return ( -1 ); // Set Button to indeterminate
  }
  if ( cf.dwEffects & CFE_UNDERLINE )
  {
    return( 1 );	 // Set Button to checked
  }
  return 0;	   // Set Button to unchecked
}

int CERichEditCtrl::IsStrikeout()
{
  CHARFORMAT cf;
  cf.cbSize = sizeof( CHARFORMAT );
  cf.dwMask = CFM_STRIKEOUT;

  DWORD dwSelMask = GetSelectionCharFormat( cf );
  bool bConsistent = false;	 // STRIKEOUT inconsistent over the whole Selection
  if ( dwSelMask & CFM_STRIKEOUT )// STRIKEOUT consistent over the whole Selection?
  {
    bConsistent = true;
  }
  if ( !bConsistent )
  {
    return ( -1 ); // Set Button to indeterminate
  }
  if ( cf.dwEffects & CFE_STRIKEOUT )
  {
    return( 1 );	 // Set Button to checked
  }
  return 0;	   // Set Button to unchecked
}

int CERichEditCtrl::IsProtected()
{
  CHARFORMAT cf;
  cf.cbSize = sizeof( CHARFORMAT );
  cf.dwMask = CFM_PROTECTED;

  DWORD dwSelMask = GetSelectionCharFormat( cf );
  bool bConsistent = false;	 // PROTECTED inconsistent over the whole Selection
  if ( dwSelMask & CFM_PROTECTED )// PROTECTED consistent over the whole Selection?
  {
    bConsistent = true;
  }
  if ( !bConsistent )
  {
    return ( -1 ); // Set Button to indeterminate
  }
  if ( cf.dwEffects & CFE_PROTECTED )
  {
    return( 1 );	 // Set Button to checked
  }
  return 0;	   // Set Button to unchecked
}

int CERichEditCtrl::IsLinked()
{
  CHARFORMAT cf;
  cf.cbSize = sizeof( CHARFORMAT );
  cf.dwMask = CFM_LINK;

  DWORD dwSelMask = GetSelectionCharFormat( cf );
  bool bConsistent = false;	 // PROTECTED inconsistent over the whole Selection
  if ( dwSelMask & CFM_LINK )// PROTECTED consistent over the whole Selection?
  {
    bConsistent = true;
  }
  if ( !bConsistent )
  {
    return ( -1 ); // Set Button to indeterminate
  }
  if ( cf.dwEffects & CFE_LINK )
  {
    return( 1 );	 // Set Button to checked
  }
  return 0;	   // Set Button to unchecked
}

void CERichEditCtrl::SetBold()
{
  CHARFORMAT cf;
  cf.cbSize = sizeof( CHARFORMAT );
  cf.dwMask = CFM_BOLD;

  DWORD dwSelMask = GetSelectionCharFormat( cf );
  // If selection is all the same toggle BOLD style
  // turn it on otherwise over the whole selection
  if (( cf.dwMask & CFM_BOLD ) & ( dwSelMask & CFM_BOLD ))
  {
    cf.dwEffects ^= CFE_BOLD;
  }
  else
  {
    cf.dwEffects |= CFE_BOLD;
  }
  cf.dwMask = CFM_BOLD;
  SetSelectionCharFormat( cf );
}

void CERichEditCtrl::SetItalic()
{
  CHARFORMAT cf;
  cf.cbSize = sizeof( CHARFORMAT );
  cf.dwMask = CFM_ITALIC;

  DWORD dwSelMask = GetSelectionCharFormat( cf );
  // If selection is all the same toggle ITALIC style
  // turn it on otherwise over the whole selection
  if (( cf.dwMask & CFM_ITALIC ) & ( dwSelMask & CFM_ITALIC ))
  {
    cf.dwEffects ^= CFE_ITALIC;
  }
  else
  {
    cf.dwEffects |= CFE_ITALIC;
  }
  cf.dwMask = CFM_ITALIC;
  SetSelectionCharFormat( cf );
}

void CERichEditCtrl::SetUnderlined()
{
  CHARFORMAT cf;
  cf.cbSize = sizeof( CHARFORMAT );
  cf.dwMask = CFM_UNDERLINE;

  DWORD dwSelMask = GetSelectionCharFormat( cf );
  // If selection is all the same toggle UNDERLINE style
  // turn it on otherwise over the whole selection
  if (( cf.dwMask & CFM_UNDERLINE ) & ( dwSelMask & CFM_UNDERLINE ))
  {
    cf.dwEffects ^= CFE_UNDERLINE;
  }
  else
  {
    cf.dwEffects |= CFE_UNDERLINE;
  }
  cf.dwMask = CFM_UNDERLINE;
  SetSelectionCharFormat( cf );
}

void CERichEditCtrl::SetStrikeout()
{
  CHARFORMAT cf;
  cf.cbSize = sizeof( CHARFORMAT );
  cf.dwMask = CFM_STRIKEOUT;

  DWORD dwSelMask = GetSelectionCharFormat( cf );
  // If selection is all the same toggle STRIKEOUT style
  // turn it on otherwise over the whole selection
  if (( cf.dwMask & CFM_STRIKEOUT ) & ( dwSelMask & CFM_STRIKEOUT ))
  {
    cf.dwEffects ^= CFE_STRIKEOUT;
  }
  else
  {
    cf.dwEffects |= CFE_STRIKEOUT;
  }
  cf.dwMask = CFM_STRIKEOUT;
  SetSelectionCharFormat( cf );
}

void CERichEditCtrl::SetProtected()
{
  CHARFORMAT cf;
  cf.cbSize = sizeof( CHARFORMAT );
  cf.dwMask = CFM_PROTECTED;

  DWORD dwSelMask = GetSelectionCharFormat( cf );
  // If selection is all the same toggle PROTECTED style
  // turn it on otherwise over the whole selection
  if (( cf.dwMask & CFM_PROTECTED ) & ( dwSelMask & CFM_PROTECTED ))
  {
    cf.dwEffects ^= CFE_PROTECTED;
  }
  else
  {
    cf.dwEffects |= CFE_PROTECTED;
  }
  cf.dwMask = CFM_PROTECTED;
  SetSelectionCharFormat( cf );
}

void CERichEditCtrl::SetLink()
{
  CHARFORMAT cf;
  cf.cbSize = sizeof( CHARFORMAT );
  cf.dwMask = CFM_LINK;

  DWORD dwSelMask = GetSelectionCharFormat( cf );
  // If selection is all the same toggle PROTECTED style
  // turn it on otherwise over the whole selection
  if (( cf.dwMask & CFM_LINK ) & ( dwSelMask & CFM_LINK ))
  {
    cf.dwEffects ^= CFE_LINK;
  }
  else
  {
    cf.dwEffects |= CFE_LINK;
  }
  cf.dwMask = CFM_LINK;
  SetSelectionCharFormat( cf );
}

int CERichEditCtrl::GetFontSize()
{
  CHARFORMAT cf;
  int nPointSize = 0;
  cf.cbSize = sizeof( CHARFORMAT );
  cf.dwMask = CFM_SIZE;
  DWORD dwSelMask = GetSelectionCharFormat( cf );
  // return only the font size it is the same over the whole selection
  if (( cf.dwMask & CFM_SIZE ) & ( dwSelMask & CFM_SIZE ))
  {
    nPointSize = cf.yHeight / 20;// convert from twips to points
  }
  return nPointSize;
}

void CERichEditCtrl::SetFontSize( int nPointSize )
{
  CHARFORMAT cf;
  cf.cbSize = sizeof( CHARFORMAT );
  cf.dwMask = CFM_SIZE;
  GetSelectionCharFormat( cf );
  nPointSize *= 20; // convert from points to twips
  cf.yHeight = nPointSize;
  cf.dwMask = CFM_SIZE;
  SetSelectionCharFormat( cf );
}

CString CERichEditCtrl::GetFontName()
{
  CHARFORMAT cf;
  cf.cbSize = sizeof( CHARFORMAT );
  cf.dwMask = CFM_FACE;
  DWORD dwSelMask = GetSelectionCharFormat( cf );
  CString strName = _T( "" );
  // return only the font name it is the same over the whole selection
  if (( cf.dwMask & CFM_FACE ) & ( dwSelMask & CFM_FACE ))
  {
    strName = cf.szFaceName;
  }
  return strName;
}

void CERichEditCtrl::SetFontName( const CString strFontName )
{
  CHARFORMAT cf;
  cf.cbSize = sizeof( CHARFORMAT );
  cf.dwMask = CFM_FACE;
  GetSelectionCharFormat( cf );
  CString strName = strFontName.Left( 31 );
  memset( cf.szFaceName, 0, sizeof( cf.szFaceName ));
  memcpy( cf.szFaceName, LPCTSTR( strName ), strFontName.GetLength() * sizeof( TCHAR ));
  cf.dwMask = CFM_FACE;
  SetSelectionCharFormat( cf );
}

void CERichEditCtrl::SetColour( COLORREF color )
{
  CHARFORMAT cf;
  cf.cbSize = sizeof( CHARFORMAT );
  cf.dwMask = CFM_COLOR;

  GetSelectionCharFormat( cf );
  cf.crTextColor = color;
  if ( cf.dwEffects & CFE_AUTOCOLOR )
  {
    cf.dwEffects ^= CFE_AUTOCOLOR;
  }
  SetSelectionCharFormat( cf );
}

// Paragraph Attributes
int CERichEditCtrl::IsRight()
{
  PARAFORMAT pf;
  pf.cbSize = sizeof( PARAFORMAT );
  pf.dwMask = PFM_ALIGNMENT | PFA_RIGHT;

  DWORD dwSelMask = GetParaFormat( pf );
  bool bConsistent = false;  // RIGHT alignment inconsistent over the whole Selection
  if ( dwSelMask & PFA_RIGHT )// RIGHT alignment consistent over the whole Selection?
  {
    bConsistent = true;
  }
  if ( !bConsistent )
  {
    return ( -1 ); // Set Button to indeterminate
  }
  if (( pf.wAlignment & 0xFF ) == PFA_RIGHT )
  {
    return( 1 );	 // Set Button to checked
  }
  return 0;	   // Set Button to unchecked
}

int CERichEditCtrl::IsLeft()
{
  PARAFORMAT pf;
  pf.cbSize = sizeof( PARAFORMAT );
  pf.dwMask = PFM_ALIGNMENT;

  DWORD dwSelMask = GetParaFormat( pf );
  bool bConsistent = false; // LEFT alignment inconsistent over the whole Selection
  if ( dwSelMask & PFA_LEFT )// LEFT alignment consistent over the whole Selection?
  {
    bConsistent = true;
  }
  if ( !bConsistent )
  {
    return ( -1 ); // Set Button to indeterminate
  }
  if (( pf.wAlignment & 0xFF ) == PFA_LEFT )
  {
    return( 1 );	 // Set Button to checked
  }
  return 0;	   // Set Button to unchecked
}

int CERichEditCtrl::IsCentered()
{
  PARAFORMAT pf;
  pf.cbSize = sizeof( PARAFORMAT );
  pf.dwMask = PFM_ALIGNMENT;

  DWORD dwSelMask = GetParaFormat( pf );
  bool bConsistent = false;	// CENTER alignment inconsistent over the whole Selection
  if (( dwSelMask & PFA_CENTER ) == PFA_CENTER )// CENTER alignment consistent over the whole Selection?
  {
    bConsistent = true;
  }
  if ( !bConsistent )
  {
    return ( -1 ); // Set Button to indeterminate
  }
  if (( pf.wAlignment & 0xFF ) == PFA_CENTER )
  {
    return( 1 );	 // Set Button to checked
  }
  return 0;	   // Set Button to unchecked
}

int CERichEditCtrl::IsJustified()
{
  PARAFORMAT pf;
  pf.cbSize = sizeof( PARAFORMAT );
  pf.dwMask = PFM_ALIGNMENT;

  DWORD dwSelMask = GetParaFormat( pf );
  bool bConsistent = false;	 // JUSTIFIED alignment inconsistent over the whole Selection
  if ( dwSelMask & PFA_JUSTIFY )// JUSTIFIED alignment consistent over the whole Selection?
  {
    bConsistent = true;
  }
  if ( !bConsistent )
  {
    return ( -1 ); // Set Button to indeterminate
  }
  if (( pf.wAlignment & 0xFF ) == PFA_JUSTIFY )
  {
    return( 1 );	 // Set Button to checked
  }
  return 0;	   // Set Button to unchecked
}

int CERichEditCtrl::IsBulleted()
{
  PARAFORMAT pf;
  pf.cbSize = sizeof( PARAFORMAT );
  pf.dwMask = PFM_ALIGNMENT | PFM_NUMBERING;

  DWORD dwSelMask = GetParaFormat( pf );
  bool bConsistent = false;	 // Paragraph NUMBERING inconsistent over the whole Selection
  if ( dwSelMask & PFM_NUMBERING )// Paragraph NUMBERING consistent over the whole Selection?
  {
    bConsistent = true;
  }
  if ( !bConsistent )
  {
    return ( -1 ); // Set Button to indeterminate
  }
  if ( pf.wNumbering & PFN_BULLET )
  {
    return( 1 );	 // Set Button to checked
  }
  return 0;	   // Set Button to unchecked
}


void CERichEditCtrl::SetRight()
{
  PARAFORMAT pf;
  pf.cbSize = sizeof( PARAFORMAT );
  pf.dwMask = PFM_ALIGNMENT;
  pf.wAlignment = PFA_RIGHT;

  SetParaFormat( pf );	// Set the paragraph.
}

void CERichEditCtrl::SetLeft()
{
  PARAFORMAT pf;
  pf.cbSize = sizeof( PARAFORMAT );
  pf.dwMask = PFM_ALIGNMENT;
  pf.wAlignment = PFA_LEFT;

  SetParaFormat( pf );	// Set the paragraph.
}

void CERichEditCtrl::SetCenter()
{
  PARAFORMAT pf;
  pf.cbSize = sizeof( PARAFORMAT );
  pf.dwMask = PFM_ALIGNMENT;
  pf.wAlignment = PFA_CENTER;

  SetParaFormat( pf );	// Set the paragraph.
}

void CERichEditCtrl::SetJustify()
{
  PARAFORMAT pf;
  pf.cbSize = sizeof( PARAFORMAT );
  pf.dwMask = PFM_ALIGNMENT;
  pf.wAlignment = PFA_JUSTIFY;

  SetParaFormat( pf );	// Set the paragraph.
}

void CERichEditCtrl::SetBullet()
{
  int iFormatted = IsBulleted();
  PARAFORMAT pf;
  pf.cbSize = sizeof( PARAFORMAT );
  pf.dwMask = PFM_NUMBERING | PFM_STARTINDENT | PFM_OFFSET;
  GetParaFormat( pf );

  if ( 1 == iFormatted )
  {
    pf.wNumbering = 0;
    pf.dxOffset = 0;
    pf.dwMask = PFM_NUMBERING | PFM_STARTINDENT | PFM_OFFSET;
  }
  else
  {
    pf.wNumbering = PFN_BULLET;
    pf.dwMask = PFM_NUMBERING;
    if ( pf.dxOffset == 0 )
    {
      pf.dxOffset = 160;
      pf.dwMask = PFM_NUMBERING | PFM_STARTINDENT | PFM_OFFSET;
    }
  }
  SetParaFormat( pf );
}

// Visual Appearance
void CERichEditCtrl::SetWordWrap( const bool bOn/*= true*/, const int iLineWidth/* = 0*/ )
{
  if ( bOn )
  {
    SetTargetDevice( NULL, iLineWidth );
  }
  else
  {
    if ( 0 == iLineWidth )
    {
      SetTargetDevice( NULL, 1 );
    }
    else
    {
      SetTargetDevice( NULL, iLineWidth );
    }
  }
}

void CERichEditCtrl::InitRichEdit()
{
  SetBackgroundColor( FALSE, GetSysColor( COLOR_WINDOW ));

  CHARFORMAT l_stCharFormat;
  l_stCharFormat.cbSize = sizeof( l_stCharFormat );
  l_stCharFormat.bCharSet = Core()->GetInterfaceSet()->m_stFontStyleText.lfCharSet;
  l_stCharFormat.bPitchAndFamily = Core()->GetInterfaceSet()->m_stFontStyleText.lfPitchAndFamily;
  l_stCharFormat.crTextColor = GetSysColor( COLOR_WINDOWTEXT );
  memcpy( l_stCharFormat.szFaceName, Core()->GetInterfaceSet()->m_stFontStyleText.lfFaceName, sizeof( l_stCharFormat.szFaceName ));
  l_stCharFormat.dwMask = CFM_CHARSET | CFM_COLOR | CFM_FACE | CFM_SIZE;

  CDC* lp_hCDC = GetDC();
  long l_Height = (( -Core()->GetInterfaceSet()->m_stFontStyleText.lfHeight ) * 72 ) / GetDeviceCaps( lp_hCDC->m_hDC, LOGPIXELSY );
  ReleaseDC( lp_hCDC );

  l_stCharFormat.yHeight = l_Height * 20;
  l_stCharFormat.dwEffects = 0;
  SetDefaultCharFormat( l_stCharFormat );
  SetSelectionCharFormat( l_stCharFormat );

  // Limit the text editor size
  SetEventMask( GetEventMask() | ENM_LINK );
  SendMessage( EM_AUTOURLDETECT, TRUE, 0 );
}

void CERichEditCtrl::FormatSelectionWithDefaultFont()
{
  CHARFORMAT l_stCharFormat;
  l_stCharFormat.cbSize = sizeof( l_stCharFormat );
  l_stCharFormat.bCharSet = Core()->GetInterfaceSet()->m_stFontStyleText.lfCharSet;
  l_stCharFormat.bPitchAndFamily = Core()->GetInterfaceSet()->m_stFontStyleText.lfPitchAndFamily;
  l_stCharFormat.crTextColor = GetSysColor( COLOR_WINDOWTEXT );
  memcpy( l_stCharFormat.szFaceName, Core()->GetInterfaceSet()->m_stFontStyleText.lfFaceName, sizeof( l_stCharFormat.szFaceName ));
  l_stCharFormat.dwMask = CFM_CHARSET | CFM_COLOR | CFM_FACE | CFM_SIZE;

  CDC* lp_hCDC = GetDC();
  long l_Height = (( -Core()->GetInterfaceSet()->m_stFontStyleText.lfHeight ) * 72 ) / GetDeviceCaps( lp_hCDC->m_hDC, LOGPIXELSY );
  ReleaseDC( lp_hCDC );

  l_stCharFormat.yHeight = l_Height * 20;
  l_stCharFormat.dwEffects = 0;
  SetSelectionCharFormat( l_stCharFormat );
}

void CERichEditCtrl::ProcessRichLinkClick( NMHDR* pNMHDR, LRESULT* pResult )
{
  ENLINK *lpELink = ( ENLINK* )pNMHDR;
  *pResult = 0;

  switch ( lpELink->msg )
  {
    default:
    {
    }
    break;

    case WM_LBUTTONDOWN:
    {
      if ( lpELink->chrg.cpMax != lpELink->chrg.cpMin )
      {
        CString l_csLink;
        CHARRANGE l_stCharRange;
        GetSel( l_stCharRange );
        SetSel( lpELink->chrg );
        l_csLink = GetSelText();
        SetSel( l_stCharRange );
        CWaitCursor l_mfcWaitCursor;
        ShellExecute( GetDesktopWindow()->m_hWnd, _T( "open" ), l_csLink, NULL, NULL, SW_NORMAL );
      }
      *pResult = 1;
    }
    break;
    case WM_LBUTTONUP:
    {
      *pResult = 1;
    }
    break;
  };
}

void CERichEditCtrl::PrintRTF( HDC hPrinterDC, LPCTSTR lp_strDocName )
{
  FORMATRANGE fr;
  int nHorizRes = GetDeviceCaps( hPrinterDC, HORZRES ),
  nVertRes = GetDeviceCaps( hPrinterDC, VERTRES ),
  nLogPixelsX = GetDeviceCaps( hPrinterDC, LOGPIXELSX ),
  nLogPixelsY = GetDeviceCaps( hPrinterDC, LOGPIXELSY );
  LONG lTextLength;   // Length of document.
  LONG lTextPrinted;  // Amount of document printed.

  // Ensure the printer DC is in MM_TEXT mode.
  SetMapMode( hPrinterDC, MM_TEXT );

  // Rendering to the same DC we are measuring.
  ZeroMemory( &fr, sizeof( fr ));
  fr.hdc = fr.hdcTarget = hPrinterDC;

  // Set up the page.
  fr.rcPage.left = fr.rcPage.top = 0;
  fr.rcPage.right = ( nHorizRes / nLogPixelsX ) * 1440;
  fr.rcPage.bottom = ( nVertRes / nLogPixelsY ) * 1440;

  // Set up 1" margins all around.
  fr.rc.left = fr.rcPage.left + 1440;  // 1440 TWIPS = 1 inch.
  fr.rc.top = fr.rcPage.top + 1440;
  fr.rc.right = fr.rcPage.right - 1440;
  fr.rc.bottom = fr.rcPage.bottom - 1440;

  // Default the range of text to print as the entire document.
  fr.chrg.cpMin = 0;
  fr.chrg.cpMax = -1;

  // Set up the print job ( standard printing stuff here ).
  DOCINFO di;
  ZeroMemory( &di, sizeof( di ));
  di.cbSize = sizeof( DOCINFO );
  di.lpszDocName = lp_strDocName;

  // Start the document.
  StartDoc( hPrinterDC, &di );

  // Find out real size of document in characters.
  lTextLength = GetTextLength();
  if ( lTextLength > 0 )
  {
    //LPBYTE lp_byteText = LPBYTE( malloc( lTextLength ));
    CHARRANGE cr;
    GetSel( cr );
    SetSel( 0, -1 );
    CString text = GetSelText();
    //LONG l_longTextSize =  GetSelText( LPSTR( lp_byteText ));
    SetSel( cr );
    //free( lp_byteText );
    lTextLength = text.GetLength();
  }

  do
  {
    // Start the page.
    StartPage( hPrinterDC );

    // Print as much text as can fit on a page. The return value is
    // the index of the first character on the next page. Using TRUE
    // for the wParam parameter causes the text to be printed.
    lTextPrinted = FormatRange( &fr, FALSE );
    DisplayBand( &fr.rc );

    EndPage( hPrinterDC );

    // If there is more text to print, adjust the range of characters
    // to start printing at the first character of the next page.
    if ( lTextPrinted < lTextLength )
    {
      fr.chrg.cpMin = lTextPrinted;
      fr.chrg.cpMax = -1;
    }
  } while ( lTextPrinted < lTextLength );

  // Tell the control to release cached information.
  FormatRange( NULL, 0 );

  EndDoc( hPrinterDC );
}

BOOL CERichEditCtrl::RtfToTxt( LPBYTE& lp_byteBuffer, DWORD& l_dwordBufferSize )
{
  BOOL l_boolResult = FALSE;

  LPBYTE lp_byteBufferLocal = NULL;
  DWORD l_dwordDwordBufferUsed = 0, l_dwordBufferSizeLocal = 0;

  l_dwordBufferSize = 0;
  lp_byteBuffer = NULL;

  l_dwordBufferSizeLocal = DWORD( GetTextLength());
  if ( l_dwordBufferSizeLocal > 0 )
  {
    l_dwordBufferSizeLocal++;

    lp_byteBufferLocal = LPBYTE( malloc( l_dwordBufferSizeLocal ));
    memset( lp_byteBufferLocal, 0, l_dwordBufferSizeLocal );

    lp_byteBuffer = lp_byteBufferLocal;
    l_dwordBufferSize = l_dwordBufferSizeLocal;

    int l_intLines = GetLineCount();

    for ( int l_intIndex = 0; l_intIndex < l_intLines; l_intIndex++ )
    {
      l_dwordDwordBufferUsed = GetLine( l_intIndex, LPTSTR( lp_byteBufferLocal ), l_dwordBufferSizeLocal );
      lp_byteBufferLocal += l_dwordDwordBufferUsed;
      l_dwordBufferSizeLocal -= l_dwordDwordBufferUsed;
      if ( l_dwordBufferSizeLocal == 0 )
      {
        break;
      }
    }

    l_dwordBufferSize = lp_byteBufferLocal - lp_byteBuffer;
    if ( l_dwordBufferSizeLocal > 0 )
    {
      *lp_byteBufferLocal = 0;
    }
    l_boolResult = TRUE;
  }

  return l_boolResult;
}
