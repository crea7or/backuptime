// Document modified at : Friday, November 15, 2002 04:05:28 AM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "CEMemDC.h"

class CButtonST : public CButton
{
    // Construction
public:
    CButtonST();
    virtual ~CButtonST();
    
public:
    
    // Overrides
    // ClassWizard generated virtual function overrides
    //{{AFX_VIRTUAL( CButtonST )
public:
    virtual void DrawItem( LPDRAWITEMSTRUCT lpDrawItemStruct );
//   virtual BOOL PreTranslateMessage( MSG* pMsg );
protected:
    virtual void PreSubclassWindow();
    virtual LRESULT DefWindowProc( UINT message, WPARAM wParam, LPARAM lParam );
    //}}AFX_VIRTUAL
    
    // Implementation
public:

    void DeleteIcon();
    void SetIcon( int nIconInId );
  
protected:
    //{{AFX_MSG( CButtonST )
    afx_msg void OnCaptureChanged( CWnd *pWnd );
    afx_msg void OnKillFocus( CWnd* pNewWnd );
    afx_msg void OnMouseMove( UINT nFlags, CPoint point );
    //}}AFX_MSG
    
    DECLARE_MESSAGE_MAP()
private:
    void DrawTheIcon( CDC* pDC, CString* title, RECT* rcItem, CRect* captionRect, BOOL IsPressed, BOOL IsDisabled );
	HICON CreateGrayscaleIcon( HICON hIcon );

    BOOL m_MouseOnButton;
    BOOL m_boolIsDefault;
	
    HICON m_hIconIn;
    HICON m_hIconGray;
/*    HBITMAP m_hBmpIn;
    HBITMAP m_hBmpGray;*/

    BYTE m_cyIcon;
    BYTE m_cxIcon;
    
    COLORREF  m_crColorBg;
    COLORREF  m_crColorFg;

};
