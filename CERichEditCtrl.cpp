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
  //	CString l_csSelText = GetSelText();
  //	DWORD l_dwordSize = l_csSelText.GetLength();
  BOOL l_boolResult;

  l_boolResult = OpenClipboard();

  if ( l_boolResult )
  {
    // Remove the current Clipboard contents
    l_boolResult = EmptyClipboard();

    if ( l_boolResult == TRUE ) //&& l_dwordSize > 0 )
    {

      // Allocate a global memory object for the text.
      LPTSTR  lp_strCopy;
      HGLOBAL m_hglbCopy;
      /*
      m_hglbCopy = GlobalAlloc( GMEM_MOVEABLE, ( l_dwordSize + 1 ) * sizeof( TCHAR ));
      if ( m_hglbCopy == NULL )
      {
      l_boolResult = FALSE;
      }
      if ( l_boolResult )
      {
      // Lock the handle and copy the text to the buffer.
      lp_strCopy = LPTSTR( GlobalLock( m_hglbCopy ));
      memcpy( lp_strCopy, LPCTSTR( l_csSelText ), l_dwordSize * sizeof( TCHAR ));
      lp_strCopy[ l_dwordSize ] = ( TCHAR ) 0;    // null character
      GlobalUnlock( m_hglbCopy );
      // Place the handle on the clipboard.
      // For the appropriate data formats...
      if ( ::SetClipboardData( CF_TEXT, m_hglbCopy ) == NULL )
      {
      GlobalFree( m_hglbCopy );
      }
      }
      */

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
      //m_ceCurrentMessage.SetMessageText( l_ceRichStorage.GetBuffer(), l_ceRichStorage.GetBufferSize());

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
          //lp_strCopy[ l_dwordSize ] = ( TCHAR ) 0;    // null character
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

/*
BOOL CERichEditCtrl::InsertBitmapFromFile( CString l_csFileName )
{
  BOOL l_boolResult = FALSE;
    IRichEditOle* l_iPtr=GetIRichEditOle();
    if ( l_iPtr != NULL )
  {
    CEnBitmap l_ceBitmap;
    if ( l_ceBitmap.LoadImage( l_csFileName ))
    {
      //			HBITMAP l_hBmp = l_ceBitmap.GetBitmap();
      CEImageDataObject::InsertBitmap( l_iPtr , l_ceBitmap );
      l_boolResult = TRUE;
    }
  }
    return l_boolResult;
}


BOOL CERichEditCtrl::InsertBitmap( HBITMAP l_hBmp )
{
    IRichEditOle* l_iPtr=GetIRichEditOle();
    if ( !l_iPtr )
  {
    return FALSE;
  }
  else
  {
    CEImageDataObject::InsertBitmap( l_iPtr , l_hBmp  );
  }
    return TRUE;
}


void CERichEditCtrl::InsertHBITMAP( HBITMAP l_hBitmap )
{
  const DWORD l_dwordIconBitmapSize = 3456;
  BYTE l_byteArrayStart[]={"{\\rtf1{\\pict\\wmetafile8\\picw634\\pich634\\picwgoal359\\pichgoal359 \r\n010009000003980300000000820300000000050000000b0200000000050000000c027a027a0282030000430f2000cc00000018001800000000007a027a02000000002800000018000000180000000100180000000000c0060000c40e0000c40e00000000000000000000\r\n"};
  BYTE l_byteArrayEnd[]={"030000000000\r\n}}"};
  // arr + 3456 + 1
  DWORD l_dwordSize = sizeof( l_byteArrayStart ) + l_dwordIconBitmapSize + sizeof( l_byteArrayEnd )  - 2; // - 2 because here two 0 terminators in the l_byteArrayStart nad l_byteArrayEnd
  LPBYTE lp_byteSmile = LPBYTE( malloc( l_dwordSize ));

  memcpy( lp_byteSmile, l_byteArrayStart, sizeof( l_byteArrayStart ));
  memcpy( lp_byteSmile + sizeof( l_byteArrayStart ) + l_dwordIconBitmapSize -1 , l_byteArrayEnd, ( sizeof( l_byteArrayEnd ) - 1 )); // -1 null terminators

  LPBYTE lp_byteBmp = lp_byteSmile + sizeof( l_byteArrayStart ) - 1;	// null terminator

  BITMAP csBitmapSize;
  // Get bitmap size
  if ( ::GetObject( l_hBitmap, sizeof(csBitmapSize), &csBitmapSize))
  {
    DWORD dwWidth = (DWORD)csBitmapSize.bmWidth;
    DWORD dwHeight = (DWORD)csBitmapSize.bmHeight;

    HDC hDC = ::GetDC(NULL);
    HDC hSrcDC = ::CreateCompatibleDC(hDC);
    HDC hDestDC = ::CreateCompatibleDC(hDC);

    HBITMAP hOldBitmap = (HBITMAP)::SelectObject( hSrcDC, l_hBitmap);

    LPBITMAPINFO lpbiSrc;
    // Fill in the BITMAPINFOHEADER
    lpbiSrc = (LPBITMAPINFO) new BYTE[sizeof(BITMAPINFOHEADER)];
    lpbiSrc->bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    lpbiSrc->bmiHeader.biWidth = dwWidth;
    lpbiSrc->bmiHeader.biHeight = dwHeight;
    lpbiSrc->bmiHeader.biPlanes = 1;
    lpbiSrc->bmiHeader.biBitCount = 32;
    lpbiSrc->bmiHeader.biCompression = BI_RGB;
    lpbiSrc->bmiHeader.biSizeImage = dwWidth * dwHeight;
    lpbiSrc->bmiHeader.biXPelsPerMeter = 0;
    lpbiSrc->bmiHeader.biYPelsPerMeter = 0;
    lpbiSrc->bmiHeader.biClrUsed = 0;
    lpbiSrc->bmiHeader.biClrImportant = 0;

    COLORREF* pSrcBits = NULL;
    HBITMAP hSrcDib = CreateDIBSection( hSrcDC, lpbiSrc, DIB_RGB_COLORS, (void **)&pSrcBits, NULL, NULL);

    HBITMAP hOldDestBmp = (HBITMAP)::SelectObject(hDestDC, hSrcDib);
    ::BitBlt(hDestDC, 0, 0, dwWidth, dwHeight, hSrcDC, 0, 0, SRCCOPY);
    ::SelectObject(hDestDC, hOldDestBmp);
    ::DeleteObject(hOldDestBmp);
    ::DeleteDC(hDestDC);

    ::SelectObject(hSrcDC, hOldBitmap);
    ::DeleteObject(hOldBitmap);
    ::DeleteDC(hSrcDC);
    ::ReleaseDC(NULL, hDC);

    if ( dwWidth == 24 &&  dwHeight == 24 )
    {
      ConvertColorrefToRtf( pSrcBits, dwWidth * dwHeight , lp_byteBmp, l_dwordIconBitmapSize );
      CERichEditMemoryStorage l_ceRichStorage( lp_byteSmile, l_dwordSize, CERichEditMemoryStorage::enModeStreamIn );
      StreamIn( SF_RTF | SFF_SELECTION , l_ceRichStorage );
    }

    delete [] lpbiSrc;
  }

  free( lp_byteSmile );
}
*/

static TCHAR hex_text[ 17 ] = { _T( "0123456789ABCDEF" ) };
/*
void CERichEditCtrl::ConvertColorrefToRtf( COLORREF* lp_crSrc, DWORD l_dwordCountOfColorRefs, LPBYTE lp_byteOut, DWORD l_dwordBufferSize )
{
  if ((( l_dwordCountOfColorRefs * 4 ) / 3 ) <= l_dwordBufferSize )
  {
    LPBYTE lp_byteArray = LPBYTE( lp_crSrc );
    LPBYTE lp_byteDst = lp_byteOut;
    DWORD l_dwordBytesCounter = 0, l_dwordTargetCounter = 0;
    while( l_dwordCountOfColorRefs > 0 )
    {
      lp_byteDst[ l_dwordTargetCounter        ] = hex_text[ BYTE ( lp_byteArray[ l_dwordBytesCounter ] >> 4 )];
      lp_byteDst[ l_dwordTargetCounter + 1 ] = hex_text[  lp_byteArray[ l_dwordBytesCounter ] & 0x0F ];
      lp_byteDst[ l_dwordTargetCounter + 2 ] = hex_text[ BYTE ( lp_byteArray[ l_dwordBytesCounter + 1 ] >> 4 )];
      lp_byteDst[ l_dwordTargetCounter + 3 ] = hex_text[  lp_byteArray[ l_dwordBytesCounter + 1 ] & 0x0F ];
      lp_byteDst[ l_dwordTargetCounter + 4 ] = hex_text[ BYTE ( lp_byteArray[ l_dwordBytesCounter + 2 ] >> 4 )];
      lp_byteDst[ l_dwordTargetCounter + 5 ] = hex_text[  lp_byteArray[ l_dwordBytesCounter + 2 ] & 0x0F ];
      l_dwordBytesCounter+= 4;
      l_dwordTargetCounter+= 6;
      l_dwordCountOfColorRefs--;
    }
  }
}
*/

/*
BOOL CERichEditCtrl::InsertBitmapFromClipboard()
{
    IRichEditOle* l_iPtr=GetIRichEditOle();
    if ( !l_iPtr )
  {
    return FALSE;
  }
  else
  {
    COleDataObject l_mfcOleDataObject;
    if ( l_mfcOleDataObject.AttachClipboard())
    {
      STGMEDIUM stgm;
      FORMATETC fm;
      if ( l_mfcOleDataObject.GetData( CF_BITMAP , &stgm, &fm ))
      {
        CEImageDataObject::InsertBitmapFromClipboard( l_iPtr , &stgm, &fm );
      }
      l_mfcOleDataObject.Detach();
    }

  }
    return TRUE;
}
 */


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

  //	int i = 0;
  //	for ( i = 0; i <= strName.GetLength()-1; i++ )
  //	{
  //		cf.szFaceName[i] = strName[i];
  //	}

  //	cf.szFaceName[i]=_T('\0');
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


  //	SendMessage( EM_SETOLECALLBACK, 0, ( LPARAM ) &m_iOleCallback );
}
/*
void CERichEditCtrl::InitRichEditFormat()
{
  SetBackgroundColor( FALSE , Core()->GetInterfaceSet()->m_crTextBackgroundColor );
  CHARFORMAT l_stCharFormat;
  l_stCharFormat.cbSize = sizeof( l_stCharFormat );
  l_stCharFormat.bCharSet =  Core()->GetInterfaceSet()->m_stFontStyleText.lfCharSet;
  l_stCharFormat.bPitchAndFamily	 = Core()->GetInterfaceSet()->m_stFontStyleText.lfPitchAndFamily;
  l_stCharFormat.crTextColor = Core()->GetInterfaceSet()->m_crTextForegroundColor;
  memcpy( l_stCharFormat.szFaceName ,Core()->GetInterfaceSet()->m_stFontStyleText.lfFaceName , LF_FACESIZE );
  l_stCharFormat.dwMask = CFM_CHARSET | CFM_COLOR | CFM_FACE | CFM_SIZE;

  CDC* lp_hCDC = GetDC();
  long l_Height = (( - Core()->GetInterfaceSet()->m_stFontStyleText.lfHeight ) * 72 ) / GetDeviceCaps( lp_hCDC->m_hDC , LOGPIXELSY );
  ReleaseDC( lp_hCDC );

  l_stCharFormat.yHeight	= l_Height * 20;
  l_stCharFormat.dwEffects  = 0;
//	SetDefaultCharFormat( l_stCharFormat );
  SetSelectionCharFormat( l_stCharFormat );
}
*/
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

    //	case WM_SETCURSOR:
    //		{
    //			HCURSOR l_hCursor;
    //			l_hCursor = LoadCursor( m_stERunTime.m_hLibrary , MAKEINTRESOURCE( IDC_HAND ));
    //
    //			if( l_hCursor != NULL )
    //			{
    //				::SetCursor( l_hCursor ) ;
    //				*pResult = 1 ;
    //				DestroyCursor( l_hCursor );
    //			}
    //		}
    //		break;

    case WM_LBUTTONDOWN:
    {

      //	GetParent()->PostMessage( MSG_INBOX_COMMAND , MSG_INBOX_COMMAND_SAVE_MESSAGE );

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
  int         nHorizRes = GetDeviceCaps( hPrinterDC, HORZRES ),
    nVertRes = GetDeviceCaps( hPrinterDC, VERTRES ),
    nLogPixelsX = GetDeviceCaps( hPrinterDC, LOGPIXELSX ),
    nLogPixelsY = GetDeviceCaps( hPrinterDC, LOGPIXELSY );
  LONG        lTextLength;   // Length of document.
  LONG        lTextPrinted;  // Amount of document printed.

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

//#ifdef USE_BANDING

    lTextPrinted = FormatRange( &fr, FALSE );
    DisplayBand( &fr.rc );

    //#else
    //
    //		lTextPrinted = FormatRange( &fr, TRUE );
    //
    //#endif

        // Print last page.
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

