// Document modified at : Sunday, March 21, 2010 4:31:24 AM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"

#include "CERichEditCtrl.h"

#include "size_utils.h"
// #include "CEImageDataObject.h"
// #include "CEnBitmap.h"


#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

RichEditState::RichEditState() {
  rich_edit_library_ = NULL;
}

RichEditState::~RichEditState() {
  if (rich_edit_library_ != NULL) {
    ::FreeLibrary(rich_edit_library_);
  }
}

RichEditState _afx_rich_edit_state_ex;

BOOL PASCAL AfxInitRichEditEx() {
  if (!::AfxInitRichEdit()) {
    return FALSE;
  }

  RichEditState* state = &_afx_rich_edit_state_ex;

  if (state->rich_edit_library_ == NULL) {
    state->rich_edit_library_ = LoadLibrary(_T( "RICHED20.DLL" ));
  }

  return state->rich_edit_library_ != NULL;
}

CERichEditCtrl::CERichEditCtrl() {
}

CERichEditCtrl::~CERichEditCtrl() {
}

BEGIN_MESSAGE_MAP(CERichEditCtrl, CRichEditCtrl)
//{{AFX_MSG_MAP( CERichEditCtrl )
//}}AFX_MSG_MAP
END_MESSAGE_MAP()

BOOL CERichEditCtrl::Create(DWORD in_dw_style, const RECT& in_rc_rect, CWnd* in_p_parent_wnd, UINT in_n_id) {
  if (!::AfxInitRichEditEx()) {
    return FALSE;
  }
  CWnd* wnd = this;

  return wnd->Create(_T( "RichEdit20W" ), NULL, in_dw_style, in_rc_rect, in_p_parent_wnd, in_n_id);
}

BOOL CERichEditCtrl::CreateEx(DWORD dw_ex_style, DWORD dw_style, const RECT& rect, CWnd* p_parent_wnd, UINT n_id) {
  if (!::AfxInitRichEditEx()) {
    return FALSE;
  }
  CWnd* wnd = this;

  return wnd->CreateEx(dw_ex_style, _T( "RichEdit20W" ), NULL, dw_style, rect, p_parent_wnd, n_id);
}

BOOL CERichEditCtrl::AutoURLDetect(BOOL in_f_enable) {
  ASSERT(::IsWindow(m_hWnd));
  return (BOOL)::SendMessage(m_hWnd, EM_AUTOURLDETECT, in_f_enable, 0);
}

void CERichEditCtrl::PasteFromClipboard() {
  if (IsClipboardFormatAvailable(::RegisterClipboardFormat(CF_RTF))) {
    PasteSpecial(::RegisterClipboardFormat(CF_RTF));
  } else if (IsClipboardFormatAvailable(CF_TEXT)) {
    PasteSpecial(CF_TEXT);
  } else if (IsClipboardFormatAvailable(CF_BITMAP)) {
    PasteSpecial(CF_BITMAP);
    // InsertBitmapFromClipboard();
  } else if (IsClipboardFormatAvailable(CF_TIFF)) {
    PasteSpecial(CF_TIFF);
  } else if (IsClipboardFormatAvailable(CF_UNICODETEXT)) {
    PasteSpecial(CF_UNICODETEXT);
  }
}

void CERichEditCtrl::CopyToClipboard() {
  BOOL result = OpenClipboard();
  if (result) {
    // Remove the current Clipboard contents
    result = EmptyClipboard();
    if (result == TRUE) {
      // Allocate a global memory object for the text.
      LPWSTR copy;
      HGLOBAL clipboard_data;
      CERichEditMemoryStorage rich_storage_txt(NULL, 0, CERichEditMemoryStorage::enModeStreamOut);
      StreamOut(SF_TEXT | SFF_SELECTION, rich_storage_txt);
      if (rich_storage_txt.GetBufferSize() > 0) {
        clipboard_data = GlobalAlloc(GMEM_MOVEABLE, rich_storage_txt.GetBufferSize() + 1);
        if (clipboard_data == NULL) {
          result = FALSE;
        } else {
          result = TRUE;
        }
        if (result) {
          // Lock the handle and copy the text to the buffer.
          copy = LPWSTR(GlobalLock(clipboard_data));
          memcpy(copy, rich_storage_txt.GetBuffer(), rich_storage_txt.GetBufferSize());
          copy[rich_storage_txt.GetBufferSize()] = (TCHAR)0;  // null character
          GlobalUnlock(clipboard_data);

          // Place the handle on the clipboard.
          // For the appropriate data formats...
          if (::SetClipboardData(CF_TEXT, clipboard_data) == NULL) {
            GlobalFree(clipboard_data);
          }
        }
      }

      CERichEditMemoryStorage rich_storage(NULL, 0, CERichEditMemoryStorage::enModeStreamOut);
      StreamOut(SF_RTF | SFF_SELECTION, rich_storage);
      if (rich_storage.GetBufferSize() > 0) {
        clipboard_data = GlobalAlloc(GMEM_MOVEABLE, rich_storage.GetBufferSize());
        if (clipboard_data == NULL) {
          result = FALSE;
        } else {
          result = TRUE;
        }
        if (result) {
          // Lock the handle and copy the text to the buffer.
          copy = LPWSTR(GlobalLock(clipboard_data));
          memcpy(copy, rich_storage.GetBuffer(), rich_storage.GetBufferSize());
          GlobalUnlock(clipboard_data);
          // Place the handle on the clipboard.
          // For the appropriate data formats...
          if (::SetClipboardData(::RegisterClipboardFormat(CF_RTF), clipboard_data) == NULL) {
            GlobalFree(clipboard_data);
          }
        }
      }
    }
    CloseClipboard();
  }
}

static TCHAR hex_text[17] = {_T( "0123456789ABCDEF" )};

int CERichEditCtrl::IsBold() {
  CHARFORMAT cf;
  cf.cbSize = sizeof(CHARFORMAT);
  cf.dwMask = CFM_BOLD;

  DWORD dw_sel_mask = GetSelectionCharFormat(cf);
  bool b_consistent = false;   // BOLD inconsistent over the whole Selection
  if (dw_sel_mask & CFM_BOLD)  // BOLD consistent over the whole Selection?
  {
    b_consistent = true;
  }
  if (!b_consistent) {
    return (-1);  // Set Button to indeterminate
  }
  if (cf.dwEffects & CFE_BOLD) {
    return (1);  // Set Button to checked
  }
  return 0;  // Set Button to unchecked
}

int CERichEditCtrl::IsItalic() {
  CHARFORMAT cf;
  cf.cbSize = sizeof(CHARFORMAT);
  cf.dwMask = CFM_ITALIC;

  DWORD dw_sel_mask = GetSelectionCharFormat(cf);
  bool b_consistent = false;     // ITALIC inconsistent over the whole Selection
  if (dw_sel_mask & CFM_ITALIC)  // ITALIC consistent over the whole Selection?
  {
    b_consistent = true;
  }
  if (!b_consistent) {
    return (-1);  // Set Button to indeterminate
  }
  if (cf.dwEffects & CFE_ITALIC) {
    return (1);  // Set Button to checked
  }
  return 0;  // Set Button to unchecked
}

int CERichEditCtrl::IsUnderlined() {
  CHARFORMAT cf;
  cf.cbSize = sizeof(CHARFORMAT);
  cf.dwMask = CFM_UNDERLINE;

  DWORD dw_sel_mask = GetSelectionCharFormat(cf);
  bool b_consistent = false;        // UNDERLINE inconsistent over the whole Selection
  if (dw_sel_mask & CFM_UNDERLINE)  // UNDERLINE consistent over the whole Selection?
  {
    b_consistent = true;
  }
  if (!b_consistent) {
    return (-1);  // Set Button to indeterminate
  }
  if (cf.dwEffects & CFE_UNDERLINE) {
    return (1);  // Set Button to checked
  }
  return 0;  // Set Button to unchecked
}

int CERichEditCtrl::IsStrikeout() {
  CHARFORMAT cf;
  cf.cbSize = sizeof(CHARFORMAT);
  cf.dwMask = CFM_STRIKEOUT;

  DWORD dw_sel_mask = GetSelectionCharFormat(cf);
  bool b_consistent = false;        // STRIKEOUT inconsistent over the whole Selection
  if (dw_sel_mask & CFM_STRIKEOUT)  // STRIKEOUT consistent over the whole Selection?
  {
    b_consistent = true;
  }
  if (!b_consistent) {
    return (-1);  // Set Button to indeterminate
  }
  if (cf.dwEffects & CFE_STRIKEOUT) {
    return (1);  // Set Button to checked
  }
  return 0;  // Set Button to unchecked
}

int CERichEditCtrl::IsProtected() {
  CHARFORMAT cf;
  cf.cbSize = sizeof(CHARFORMAT);
  cf.dwMask = CFM_PROTECTED;

  DWORD dw_sel_mask = GetSelectionCharFormat(cf);
  bool b_consistent = false;        // PROTECTED inconsistent over the whole Selection
  if (dw_sel_mask & CFM_PROTECTED)  // PROTECTED consistent over the whole Selection?
  {
    b_consistent = true;
  }
  if (!b_consistent) {
    return (-1);  // Set Button to indeterminate
  }
  if (cf.dwEffects & CFE_PROTECTED) {
    return (1);  // Set Button to checked
  }
  return 0;  // Set Button to unchecked
}

int CERichEditCtrl::IsLinked() {
  CHARFORMAT cf;
  cf.cbSize = sizeof(CHARFORMAT);
  cf.dwMask = CFM_LINK;

  DWORD dw_sel_mask = GetSelectionCharFormat(cf);
  bool b_consistent = false;   // PROTECTED inconsistent over the whole Selection
  if (dw_sel_mask & CFM_LINK)  // PROTECTED consistent over the whole Selection?
  {
    b_consistent = true;
  }
  if (!b_consistent) {
    return (-1);  // Set Button to indeterminate
  }
  if (cf.dwEffects & CFE_LINK) {
    return (1);  // Set Button to checked
  }
  return 0;  // Set Button to unchecked
}

void CERichEditCtrl::SetBold() {
  CHARFORMAT cf;
  cf.cbSize = sizeof(CHARFORMAT);
  cf.dwMask = CFM_BOLD;

  DWORD dw_sel_mask = GetSelectionCharFormat(cf);
  // If selection is all the same toggle BOLD style
  // turn it on otherwise over the whole selection
  if ((cf.dwMask & CFM_BOLD) & (dw_sel_mask & CFM_BOLD)) {
    cf.dwEffects ^= CFE_BOLD;
  } else {
    cf.dwEffects |= CFE_BOLD;
  }
  cf.dwMask = CFM_BOLD;
  SetSelectionCharFormat(cf);
}

void CERichEditCtrl::SetItalic() {
  CHARFORMAT cf;
  cf.cbSize = sizeof(CHARFORMAT);
  cf.dwMask = CFM_ITALIC;

  DWORD dw_sel_mask = GetSelectionCharFormat(cf);
  // If selection is all the same toggle ITALIC style
  // turn it on otherwise over the whole selection
  if ((cf.dwMask & CFM_ITALIC) & (dw_sel_mask & CFM_ITALIC)) {
    cf.dwEffects ^= CFE_ITALIC;
  } else {
    cf.dwEffects |= CFE_ITALIC;
  }
  cf.dwMask = CFM_ITALIC;
  SetSelectionCharFormat(cf);
}

void CERichEditCtrl::SetUnderlined() {
  CHARFORMAT cf;
  cf.cbSize = sizeof(CHARFORMAT);
  cf.dwMask = CFM_UNDERLINE;

  DWORD dw_sel_mask = GetSelectionCharFormat(cf);
  // If selection is all the same toggle UNDERLINE style
  // turn it on otherwise over the whole selection
  if ((cf.dwMask & CFM_UNDERLINE) & (dw_sel_mask & CFM_UNDERLINE)) {
    cf.dwEffects ^= CFE_UNDERLINE;
  } else {
    cf.dwEffects |= CFE_UNDERLINE;
  }
  cf.dwMask = CFM_UNDERLINE;
  SetSelectionCharFormat(cf);
}

void CERichEditCtrl::SetStrikeout() {
  CHARFORMAT cf;
  cf.cbSize = sizeof(CHARFORMAT);
  cf.dwMask = CFM_STRIKEOUT;

  DWORD dw_sel_mask = GetSelectionCharFormat(cf);
  // If selection is all the same toggle STRIKEOUT style
  // turn it on otherwise over the whole selection
  if ((cf.dwMask & CFM_STRIKEOUT) & (dw_sel_mask & CFM_STRIKEOUT)) {
    cf.dwEffects ^= CFE_STRIKEOUT;
  } else {
    cf.dwEffects |= CFE_STRIKEOUT;
  }
  cf.dwMask = CFM_STRIKEOUT;
  SetSelectionCharFormat(cf);
}

void CERichEditCtrl::SetProtected() {
  CHARFORMAT cf;
  cf.cbSize = sizeof(CHARFORMAT);
  cf.dwMask = CFM_PROTECTED;

  DWORD dw_sel_mask = GetSelectionCharFormat(cf);
  // If selection is all the same toggle PROTECTED style
  // turn it on otherwise over the whole selection
  if ((cf.dwMask & CFM_PROTECTED) & (dw_sel_mask & CFM_PROTECTED)) {
    cf.dwEffects ^= CFE_PROTECTED;
  } else {
    cf.dwEffects |= CFE_PROTECTED;
  }
  cf.dwMask = CFM_PROTECTED;
  SetSelectionCharFormat(cf);
}

void CERichEditCtrl::SetLink() {
  CHARFORMAT cf;
  cf.cbSize = sizeof(CHARFORMAT);
  cf.dwMask = CFM_LINK;

  DWORD dw_sel_mask = GetSelectionCharFormat(cf);
  // If selection is all the same toggle PROTECTED style
  // turn it on otherwise over the whole selection
  if ((cf.dwMask & CFM_LINK) & (dw_sel_mask & CFM_LINK)) {
    cf.dwEffects ^= CFE_LINK;
  } else {
    cf.dwEffects |= CFE_LINK;
  }
  cf.dwMask = CFM_LINK;
  SetSelectionCharFormat(cf);
}

int CERichEditCtrl::GetFontSize() {
  CHARFORMAT cf;
  int n_point_size = 0;
  cf.cbSize = sizeof(CHARFORMAT);
  cf.dwMask = CFM_SIZE;
  DWORD dw_sel_mask = GetSelectionCharFormat(cf);
  // return only the font size it is the same over the whole selection
  if ((cf.dwMask & CFM_SIZE) & (dw_sel_mask & CFM_SIZE)) {
    n_point_size = cf.yHeight / 20;  // convert from twips to points
  }
  return n_point_size;
}

void CERichEditCtrl::SetFontSize(int n_point_size) {
  CHARFORMAT cf;
  cf.cbSize = sizeof(CHARFORMAT);
  cf.dwMask = CFM_SIZE;
  GetSelectionCharFormat(cf);
  n_point_size *= 20;  // convert from points to twips
  cf.yHeight = n_point_size;
  cf.dwMask = CFM_SIZE;
  SetSelectionCharFormat(cf);
}

CString CERichEditCtrl::GetFontName() {
  CHARFORMAT cf;
  cf.cbSize = sizeof(CHARFORMAT);
  cf.dwMask = CFM_FACE;
  DWORD dw_sel_mask = GetSelectionCharFormat(cf);
  CString str_name = _T( "" );
  // return only the font name it is the same over the whole selection
  if ((cf.dwMask & CFM_FACE) & (dw_sel_mask & CFM_FACE)) {
    str_name = cf.szFaceName;
  }
  return str_name;
}

void CERichEditCtrl::SetFontName(const CString str_font_name) {
  CHARFORMAT cf;
  cf.cbSize = sizeof(CHARFORMAT);
  cf.dwMask = CFM_FACE;
  GetSelectionCharFormat(cf);
  CString str_name = str_font_name.Left(31);
  memset(cf.szFaceName, 0, sizeof(cf.szFaceName));
  memcpy(cf.szFaceName, LPCWSTR(str_name), str_font_name.GetLength() * sizeof(TCHAR));
  cf.dwMask = CFM_FACE;
  SetSelectionCharFormat(cf);
}

void CERichEditCtrl::SetColour(COLORREF color) {
  CHARFORMAT cf;
  cf.cbSize = sizeof(CHARFORMAT);
  cf.dwMask = CFM_COLOR;

  GetSelectionCharFormat(cf);
  cf.crTextColor = color;
  if (cf.dwEffects & CFE_AUTOCOLOR) {
    cf.dwEffects ^= CFE_AUTOCOLOR;
  }
  SetSelectionCharFormat(cf);
}

// Paragraph Attributes
int CERichEditCtrl::IsRight() {
  PARAFORMAT pf;
  pf.cbSize = sizeof(PARAFORMAT);
  pf.dwMask = PFM_ALIGNMENT | PFA_RIGHT;

  DWORD dw_sel_mask = GetParaFormat(pf);
  bool b_consistent = false;    // RIGHT alignment inconsistent over the whole Selection
  if (dw_sel_mask & PFA_RIGHT)  // RIGHT alignment consistent over the whole Selection?
  {
    b_consistent = true;
  }
  if (!b_consistent) {
    return (-1);  // Set Button to indeterminate
  }
  if ((pf.wAlignment & 0xFF) == PFA_RIGHT) {
    return (1);  // Set Button to checked
  }
  return 0;  // Set Button to unchecked
}

int CERichEditCtrl::IsLeft() {
  PARAFORMAT pf;
  pf.cbSize = sizeof(PARAFORMAT);
  pf.dwMask = PFM_ALIGNMENT;

  DWORD dw_sel_mask = GetParaFormat(pf);
  bool b_consistent = false;   // LEFT alignment inconsistent over the whole Selection
  if (dw_sel_mask & PFA_LEFT)  // LEFT alignment consistent over the whole Selection?
  {
    b_consistent = true;
  }
  if (!b_consistent) {
    return (-1);  // Set Button to indeterminate
  }
  if ((pf.wAlignment & 0xFF) == PFA_LEFT) {
    return (1);  // Set Button to checked
  }
  return 0;  // Set Button to unchecked
}

int CERichEditCtrl::IsCentered() {
  PARAFORMAT pf;
  pf.cbSize = sizeof(PARAFORMAT);
  pf.dwMask = PFM_ALIGNMENT;

  DWORD dw_sel_mask = GetParaFormat(pf);
  bool b_consistent = false;                     // CENTER alignment inconsistent over the whole Selection
  if ((dw_sel_mask & PFA_CENTER) == PFA_CENTER)  // CENTER alignment consistent over the whole Selection?
  {
    b_consistent = true;
  }
  if (!b_consistent) {
    return (-1);  // Set Button to indeterminate
  }
  if ((pf.wAlignment & 0xFF) == PFA_CENTER) {
    return (1);  // Set Button to checked
  }
  return 0;  // Set Button to unchecked
}

int CERichEditCtrl::IsJustified() {
  PARAFORMAT pf;
  pf.cbSize = sizeof(PARAFORMAT);
  pf.dwMask = PFM_ALIGNMENT;

  DWORD dw_sel_mask = GetParaFormat(pf);
  bool b_consistent = false;      // JUSTIFIED alignment inconsistent over the whole Selection
  if (dw_sel_mask & PFA_JUSTIFY)  // JUSTIFIED alignment consistent over the whole Selection?
  {
    b_consistent = true;
  }
  if (!b_consistent) {
    return (-1);  // Set Button to indeterminate
  }
  if ((pf.wAlignment & 0xFF) == PFA_JUSTIFY) {
    return (1);  // Set Button to checked
  }
  return 0;  // Set Button to unchecked
}

int CERichEditCtrl::IsBulleted() {
  PARAFORMAT pf;
  pf.cbSize = sizeof(PARAFORMAT);
  pf.dwMask = PFM_ALIGNMENT | PFM_NUMBERING;

  DWORD dw_sel_mask = GetParaFormat(pf);
  bool b_consistent = false;        // Paragraph NUMBERING inconsistent over the whole Selection
  if (dw_sel_mask & PFM_NUMBERING)  // Paragraph NUMBERING consistent over the whole Selection?
  {
    b_consistent = true;
  }
  if (!b_consistent) {
    return (-1);  // Set Button to indeterminate
  }
  if (pf.wNumbering & PFN_BULLET) {
    return (1);  // Set Button to checked
  }
  return 0;  // Set Button to unchecked
}

void CERichEditCtrl::SetRight() {
  PARAFORMAT pf;
  pf.cbSize = sizeof(PARAFORMAT);
  pf.dwMask = PFM_ALIGNMENT;
  pf.wAlignment = PFA_RIGHT;

  SetParaFormat(pf);  // Set the paragraph.
}

void CERichEditCtrl::SetLeft() {
  PARAFORMAT pf;
  pf.cbSize = sizeof(PARAFORMAT);
  pf.dwMask = PFM_ALIGNMENT;
  pf.wAlignment = PFA_LEFT;

  SetParaFormat(pf);  // Set the paragraph.
}

void CERichEditCtrl::SetCenter() {
  PARAFORMAT pf;
  pf.cbSize = sizeof(PARAFORMAT);
  pf.dwMask = PFM_ALIGNMENT;
  pf.wAlignment = PFA_CENTER;

  SetParaFormat(pf);  // Set the paragraph.
}

void CERichEditCtrl::SetJustify() {
  PARAFORMAT pf;
  pf.cbSize = sizeof(PARAFORMAT);
  pf.dwMask = PFM_ALIGNMENT;
  pf.wAlignment = PFA_JUSTIFY;

  SetParaFormat(pf);  // Set the paragraph.
}

void CERichEditCtrl::SetBullet() {
  int i_formatted = IsBulleted();
  PARAFORMAT pf;
  pf.cbSize = sizeof(PARAFORMAT);
  pf.dwMask = PFM_NUMBERING | PFM_STARTINDENT | PFM_OFFSET;
  GetParaFormat(pf);

  if (1 == i_formatted) {
    pf.wNumbering = 0;
    pf.dxOffset = 0;
    pf.dwMask = PFM_NUMBERING | PFM_STARTINDENT | PFM_OFFSET;
  } else {
    pf.wNumbering = PFN_BULLET;
    pf.dwMask = PFM_NUMBERING;
    if (pf.dxOffset == 0) {
      pf.dxOffset = 160;
      pf.dwMask = PFM_NUMBERING | PFM_STARTINDENT | PFM_OFFSET;
    }
  }
  SetParaFormat(pf);
}

// Visual Appearance
void CERichEditCtrl::SetWordWrap(const bool b_on /*= true*/, const int i_line_width /* = 0*/) {
  if (b_on) {
    SetTargetDevice(NULL, i_line_width);
  } else {
    if (0 == i_line_width) {
      SetTargetDevice(NULL, 1);
    } else {
      SetTargetDevice(NULL, i_line_width);
    }
  }
}

void CERichEditCtrl::InitRichEdit() {
  SetBackgroundColor(FALSE, GetSysColor(COLOR_WINDOW));

  CHARFORMAT char_format;
  char_format.cbSize = sizeof(char_format);
  char_format.bCharSet = Core()->GetInterfaceSet()->font_style_text_.lfCharSet;
  char_format.bPitchAndFamily = Core()->GetInterfaceSet()->font_style_text_.lfPitchAndFamily;
  char_format.crTextColor = GetSysColor(COLOR_WINDOWTEXT);
  memcpy(char_format.szFaceName, Core()->GetInterfaceSet()->font_style_text_.lfFaceName, sizeof(char_format.szFaceName));
  char_format.dwMask = CFM_CHARSET | CFM_COLOR | CFM_FACE | CFM_SIZE;

  CDC* cdc = GetDC();
  long height = ((-Core()->GetInterfaceSet()->font_style_text_.lfHeight) * 72) / GetDeviceCaps(cdc->m_hDC, LOGPIXELSY);
  ReleaseDC(cdc);

  char_format.yHeight = height * 20;
  char_format.dwEffects = 0;
  SetDefaultCharFormat(char_format);
  SetSelectionCharFormat(char_format);

  // Limit the text editor size
  SetEventMask(GetEventMask() | ENM_LINK);
  SendMessage(EM_AUTOURLDETECT, TRUE, 0);
}

void CERichEditCtrl::FormatSelectionWithDefaultFont() {
  CHARFORMAT char_format;
  char_format.cbSize = sizeof(char_format);
  char_format.bCharSet = Core()->GetInterfaceSet()->font_style_text_.lfCharSet;
  char_format.bPitchAndFamily = Core()->GetInterfaceSet()->font_style_text_.lfPitchAndFamily;
  char_format.crTextColor = GetSysColor(COLOR_WINDOWTEXT);
  memcpy(char_format.szFaceName, Core()->GetInterfaceSet()->font_style_text_.lfFaceName, sizeof(char_format.szFaceName));
  char_format.dwMask = CFM_CHARSET | CFM_COLOR | CFM_FACE | CFM_SIZE;

  CDC* cdc = GetDC();
  long height = ((-Core()->GetInterfaceSet()->font_style_text_.lfHeight) * 72) / GetDeviceCaps(cdc->m_hDC, LOGPIXELSY);
  ReleaseDC(cdc);

  char_format.yHeight = height * 20;
  char_format.dwEffects = 0;
  SetSelectionCharFormat(char_format);
}

void CERichEditCtrl::ProcessRichLinkClick(NMHDR* notification, LRESULT* result) {
  ENLINK* lp_e_link = (ENLINK*)notification;
  *result = 0;

  switch (lp_e_link->msg) {
    default: {
    } break;

    case WM_LBUTTONDOWN: {
      if (lp_e_link->chrg.cpMax != lp_e_link->chrg.cpMin) {
        CString link;
        CHARRANGE char_range;
        GetSel(char_range);
        SetSel(lp_e_link->chrg);
        link = GetSelText();
        SetSel(char_range);
        CWaitCursor wait_cursor;
        ShellExecute(GetDesktopWindow()->m_hWnd, _T( "open" ), link, NULL, NULL, SW_NORMAL);
      }
      *result = 1;
    } break;
    case WM_LBUTTONUP: {
      *result = 1;
    } break;
  };
}

void CERichEditCtrl::PrintRTF(HDC h_printer_dc, LPCWSTR doc_name) {
  FORMATRANGE fr;
  int n_horiz_res = GetDeviceCaps(h_printer_dc, HORZRES), n_vert_res = GetDeviceCaps(h_printer_dc, VERTRES),
      n_log_pixels_x = GetDeviceCaps(h_printer_dc, LOGPIXELSX), n_log_pixels_y = GetDeviceCaps(h_printer_dc, LOGPIXELSY);
  LONG l_text_length;   // Length of document.
  LONG l_text_printed;  // Amount of document printed.

  // Ensure the printer DC is in MM_TEXT mode.
  SetMapMode(h_printer_dc, MM_TEXT);

  // Rendering to the same DC we are measuring.
  ZeroMemory(&fr, sizeof(fr));
  fr.hdc = fr.hdcTarget = h_printer_dc;

  // Set up the page.
  fr.rcPage.left = fr.rcPage.top = 0;
  fr.rcPage.right = (n_horiz_res / n_log_pixels_x) * 1440;
  fr.rcPage.bottom = (n_vert_res / n_log_pixels_y) * 1440;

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
  ZeroMemory(&di, sizeof(di));
  di.cbSize = sizeof(DOCINFO);
  di.lpszDocName = doc_name;

  // Start the document.
  StartDoc(h_printer_dc, &di);

  // Find out real size of document in characters.
  l_text_length = GetTextLength();
  if (l_text_length > 0) {
    // LPBYTE lp_byteText = LPBYTE( malloc( lTextLength ));
    CHARRANGE cr;
    GetSel(cr);
    SetSel(0, -1);
    CString text = GetSelText();
    // LONG l_longTextSize =  GetSelText( LPSTR( lp_byteText ));
    SetSel(cr);
    // free( lp_byteText );
    l_text_length = text.GetLength();
  }

  do {
    // Start the page.
    StartPage(h_printer_dc);

    // Print as much text as can fit on a page. The return value is
    // the index of the first character on the next page. Using TRUE
    // for the wParam parameter causes the text to be printed.
    l_text_printed = FormatRange(&fr, FALSE);
    DisplayBand(&fr.rc);

    EndPage(h_printer_dc);

    // If there is more text to print, adjust the range of characters
    // to start printing at the first character of the next page.
    if (l_text_printed < l_text_length) {
      fr.chrg.cpMin = l_text_printed;
      fr.chrg.cpMax = -1;
    }
  } while (l_text_printed < l_text_length);

  // Tell the control to release cached information.
  FormatRange(NULL, 0);

  EndDoc(h_printer_dc);
}

BOOL CERichEditCtrl::RtfToTxt(std::wstring* text) {
  if (!text)
    return FALSE;
  text->clear();
  if (!::IsWindow(GetSafeHwnd())) {
    return FALSE;
  }
  GETTEXTLENGTHEX length = {GTL_NUMCHARS | GTL_PRECISE | GTL_USECRLF, 1200};
  const LRESULT characters = SendMessage(EM_GETTEXTLENGTHEX, reinterpret_cast<WPARAM>(&length));
  if (characters < 0 || static_cast<uint64_t>(characters) >= MAXDWORD / sizeof(wchar_t)) {
    return FALSE;
  }
  const DWORD capacity = static_cast<DWORD>((characters + 1) * sizeof(wchar_t));
  std::wstring candidate(static_cast<size_t>(characters) + 1, L'\0');
  GETTEXTEX request = {capacity, GT_USECRLF, 1200, nullptr, nullptr};
  const LRESULT copied = SendMessage(EM_GETTEXTEX, reinterpret_cast<WPARAM>(&request), reinterpret_cast<LPARAM>(candidate.data()));
  if (copied < 0 || copied > characters) {
    return FALSE;
  }
  candidate.resize(static_cast<size_t>(copied));
  *text = std::move(candidate);
  return TRUE;
}
