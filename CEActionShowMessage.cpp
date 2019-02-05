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

CEActionShowMessage::CEActionShowMessage() : Action( TYPE_ACTION_SHOWMESSAGE )
{}

CEActionShowMessage::~CEActionShowMessage()
{}

CEActionShowMessage& CEActionShowMessage::operator=( const CEActionShowMessage & actionObject )
{
  Entry::operator =( actionObject );
  return *this;
}

CEActionShowMessage::CEActionShowMessage( const CEActionShowMessage &actionObject ) // copy
{
  *this = actionObject;
}

LPENTRY CEActionShowMessage::GetNewCopy()
{
  LPACTIONSHOWMESSAGE entryPtr = new CEActionShowMessage;
  *entryPtr = *this;
  return entryPtr;
}

BOOL CEActionShowMessage::StartAction()
{
  BOOL result = FALSE;
  CWnd* lp_mfcWnd = AfxGetMainWnd();
  PostMessage( lp_mfcWnd->m_hWnd, MSG_SHOWWINDOW, 0, 0 );
  AfxMessageBox( m_csInfo );
  result = TRUE;
  return result;
}

BOOL CEActionShowMessage::Edit( DWORD )
{
  BOOL result = FALSE;
  CEActionShowMessageDlg l_mfcDialog( this );
  if ( l_mfcDialog.DoModal() == IDOK )
  {
    result = TRUE;
  }
  return result;
}
