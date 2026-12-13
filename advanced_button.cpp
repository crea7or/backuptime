// Document modified at : Monday, March 22, 2010 2:54:07 AM , by user : Pavel Sokolov , from computer : CREA7OR
// advanced_button.cpp : implementation file
#include "stdafx.h"
#include "checked_conversion.h"
#include "advanced_button.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

CEAdvButton::CEAdvButton()
{
  SetInvert( FALSE );
  m_boolMonitorAdvButtonsInside = FALSE;
}

CEAdvButton::~CEAdvButton()
{}

BEGIN_MESSAGE_MAP( CEAdvButton, CButton )
  //{{AFX_MSG_MAP(CEAdvButton)
  ON_CONTROL_REFLECT_EX( BN_CLICKED, OnClicked )
  //}}AFX_MSG_MAP
END_MESSAGE_MAP()

void CEAdvButton::AddControlToList( const int l_intID )
{
  m_caIDs.Add( l_intID );
}

void CEAdvButton::ClearList()
{
  m_caIDs.RemoveAll();
}

void CEAdvButton::SetCheck( const int l_intCheck )
{
  if ( l_intCheck == 0 )
  {
    EnableList( FALSE );
  }
  else
  {
    EnableList( TRUE );
  }
  CButton::SetCheck( l_intCheck );
}

/*void CEAdvButton::SetCheck( const BOOL l_boolCheck )
{
  EnableList( l_boolCheck );
  CButton::SetCheck( l_boolCheck ? 1 : 0 );
}*/

void CEAdvButton::EnableList( BOOL l_boolEnable )
{
  CWnd* mfcWndPtr;
  CEAdvButton* lp_ceAdvButton;

  if ( m_boolInvert )
  {
    if ( l_boolEnable )
    {
      l_boolEnable = FALSE;
    }
    else
    {
      l_boolEnable = TRUE;
    }
  }
  int l_intSize = checked_conversion::Count<int>(m_caIDs.GetSize());
  for ( int cnt = 0; cnt < l_intSize; cnt++ )
  {
    mfcWndPtr = GetParent()->GetDlgItem( m_caIDs.GetAt( cnt ));
    mfcWndPtr->EnableWindow( l_boolEnable );
    if ( m_boolMonitorAdvButtonsInside )
    {
      lp_ceAdvButton = dynamic_cast< CEAdvButton* >( mfcWndPtr );
      if ( lp_ceAdvButton != NULL )
      {
        if ( l_boolEnable )
        {
          lp_ceAdvButton->EnableList( lp_ceAdvButton->GetCheck());
        }
        else
        {
          lp_ceAdvButton->EnableList( FALSE ); //  hide
        }
      }
    }
  }
}
BOOL  CEAdvButton::OnClicked()
{
  SetCheck( GetCheck());
  return FALSE;
}
