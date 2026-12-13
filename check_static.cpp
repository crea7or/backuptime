// Document modified at : Wednesday, June 12, 2002 02:34:09 AM , by user : Pavel Sokolov , from computer : CREA7OR
// CheckStatic.cpp : implementation file
#include "stdafx.h"
#include "checked_conversion.h"
#include "resource.h"
#include "check_static.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

CECheckStatic::CECheckStatic()
{}

CECheckStatic::~CECheckStatic()
{}

BEGIN_MESSAGE_MAP( CECheckStatic, CStatic )
  //{{AFX_MSG_MAP( CECheckStatic )
  //}}AFX_MSG_MAP
END_MESSAGE_MAP()

BOOL CECheckStatic::Init()
{
  // Get the static size
  GetWindowRect( &m_rcStatic );
  ScreenToClient( &m_rcStatic );
  // Grab the caption off the static
  // We are going to put it on the button so it is aligned nicely
  CString l_csCaption;
  GetWindowText( l_csCaption );
  SetWindowText( NULL );
  // Now figure out how long the string is
  CDC* lp_cmDC = this->GetDC();
  CSize l_cmSize = lp_cmDC->GetTextExtent( l_csCaption );
  // Add a bit for the button itself
  if ( l_cmSize.cy < 20 )
  {
    l_cmSize.cy = 20;
  }
  l_cmSize.cx += 10;
  CRect l_crCheckbox( m_rcStatic.left, m_rcStatic.top, m_rcStatic.left + l_cmSize.cx, m_rcStatic.top + l_cmSize.cy );
  if ( !m_ctrlCheckBox.Create( l_csCaption, WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_CHECKBOX, l_crCheckbox, this, GetDlgCtrlID()))
  {
    return FALSE;
  }
  m_ctrlCheckBox.SetFont( this->GetFont());
  m_ctrlCheckBox.SetCheck( FALSE );
  // Build a list of dialog item ID's
  int l_intID;
  CWnd * lp_ctrlWnd = this;
  while ( TRUE )
  {
    lp_ctrlWnd = GetParent()->GetNextDlgTabItem( lp_ctrlWnd, TRUE );
    l_intID = ::GetDlgCtrlID( lp_ctrlWnd->m_hWnd );
    for ( int i = 0; i < m_caIDsList.GetSize(); i++ )
    {
      if ( m_caIDsList[ i ] == l_intID )
      {
        return TRUE;
      }
    }
    m_caIDsList.Add( l_intID );
  }
}

BOOL CECheckStatic::GetCheck()
{
  return m_ctrlCheckBox.GetCheck();
}

void CECheckStatic::AddItem( int l_intID )
{
  m_caItemsList.Add( l_intID );
}

void CECheckStatic::ClearItems()
{
  m_caItemsList.RemoveAll();
}

BOOL CECheckStatic::OnCommand( WPARAM wParam, LPARAM lParam )
{
  if ( wParam == UINT( GetDlgCtrlID()))
  {
    SetCheck( !m_ctrlCheckBox.GetCheck());
    return TRUE;
  }
  return CStatic::OnCommand( wParam, lParam );
}

void CECheckStatic::SetCheck( BOOL l_boolCheck )
{
  m_ctrlCheckBox.SetCheck( l_boolCheck );
  int l_intArraySize;
  int l_intCounter;
  CWnd* lp_ctrlWnd;
  CRect l_cmRect;
  l_intArraySize = checked_conversion::Count<int>(m_caItemsList.GetSize());
  if ( l_intArraySize > 0 )
  {
    for ( l_intCounter = 0; l_intCounter < l_intArraySize; l_intCounter++ )
    {
      GetParent()->GetDlgItem( m_caItemsList[ l_intCounter ] )->EnableWindow( l_boolCheck );
    }
  }
  else
  {
    l_intArraySize = checked_conversion::Count<int>(m_caIDsList.GetSize());
    for ( l_intCounter = 0; l_intCounter < l_intArraySize; l_intCounter++ )
    {
      lp_ctrlWnd = GetParent()->GetDlgItem( m_caIDsList[ l_intCounter ] );
      // We grab the rect of the item, put it into client co-ord's and only modify items inside our static box
      lp_ctrlWnd->GetWindowRect( &l_cmRect );
      ScreenToClient( &l_cmRect );
      if ( m_rcStatic.PtInRect( l_cmRect.TopLeft()) && m_rcStatic.PtInRect( l_cmRect.BottomRight()))
      {
        lp_ctrlWnd->EnableWindow( l_boolCheck );
      }
    }
  }
}
