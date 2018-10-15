// Document modified at : Wednesday, November 20, 2002 11:00:31 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CEActionShowMessage.cpp: implementation of the CEActionShowMessage class.
#include "stdafx.h"
#include "CEActionShowMessage.h"
#include "CEActionShowMessageDlg.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

CEActionShowMessage::CEActionShowMessage() : CEAction( TYPE_ACTION_SHOWMESSAGE )
{}

CEActionShowMessage::~CEActionShowMessage()
{}

CEActionShowMessage& CEActionShowMessage::operator=( const CEActionShowMessage & actionObject )
{
  CEEntry::operator =( actionObject );
  return *this;
}

CEActionShowMessage::CEActionShowMessage( const CEActionShowMessage &actionObject ) // copy
{
  *this = actionObject;
}

BOOL CEActionShowMessage::Serialize( CArchive* lp_mfcArchive )
{
  BOOL l_boolResult = TRUE;
  l_boolResult = CEEntry::Serialize( lp_mfcArchive );
  return l_boolResult;
}

LPENTRY CEActionShowMessage::GetNewCopy()
{
  LPACTIONSHOWMESSAGE lp_ceEntry = new CEActionShowMessage;
  *lp_ceEntry = *this;
  return lp_ceEntry;
}

BOOL CEActionShowMessage::StartAction()
{
  BOOL l_boolResult = FALSE;
  CWnd* lp_mfcWnd = AfxGetMainWnd();
  PostMessage( lp_mfcWnd->m_hWnd, MSG_SHOWWINDOW, 0, 0 );
  AfxMessageBox( m_csInfo );
  l_boolResult = TRUE;
  return l_boolResult;
}

BOOL CEActionShowMessage::Edit( DWORD )
{
  BOOL l_boolResult = FALSE;
  CEActionShowMessageDlg l_mfcDialog( this );
  if ( l_mfcDialog.DoModal() == IDOK )
  {
    l_boolResult = TRUE;
  }
  return l_boolResult;
}
