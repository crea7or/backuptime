// Document modified at : Wednesday, November 20, 2002 11:00:31 PM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"
#include "action_show_message.h"
#include "action_show_message_dialog.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

ActionShowMessage::ActionShowMessage() : Action( TYPE_ACTION_SHOWMESSAGE )
{}

ActionShowMessage::~ActionShowMessage()
{}

ActionShowMessage& ActionShowMessage::operator=( const ActionShowMessage & actionObject )
{
  Entry::operator =( actionObject );
  return *this;
}

ActionShowMessage::ActionShowMessage( const ActionShowMessage &actionObject ) // copy
{
  *this = actionObject;
}

LPENTRY ActionShowMessage::GetNewCopy()
{
  LPACTIONSHOWMESSAGE entryPtr = new ActionShowMessage;
  *entryPtr = *this;
  return entryPtr;
}

BOOL ActionShowMessage::StartAction()
{
  BOOL result = FALSE;
  CWnd* lp_mfcWnd = AfxGetMainWnd();
  PostMessage( lp_mfcWnd->m_hWnd, MSG_SHOWWINDOW, 0, 0 );
  AfxMessageBox( m_csInfo );
  result = TRUE;
  return result;
}

BOOL ActionShowMessage::Edit( DWORD )
{
  BOOL result = FALSE;
  ActionShowMessageDialog l_mfcDialog( this );
  if ( l_mfcDialog.DoModal() == IDOK )
  {
    result = TRUE;
  }
  return result;
}
