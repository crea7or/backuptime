// Document modified at : Wednesday, November 20, 2002 11:00:31 PM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"

#include "action_show_message.h"

#include "action_show_message_dialog.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

ActionShowMessage::ActionShowMessage() : Action(TYPE_ACTION_SHOWMESSAGE) {
}

ActionShowMessage::~ActionShowMessage() {
}

LPENTRY ActionShowMessage::GetNewCopy() {
  LPACTIONSHOWMESSAGE entryPtr = new ActionShowMessage;
  *entryPtr = *this;
  return entryPtr;
}

BOOL ActionShowMessage::StartAction(const Job*) {
  RequestMainWindow();
  return DisplayMessage(info) != 0;
}

void ActionShowMessage::RequestMainWindow() {
  CWnd* mfcWndPtr = AfxGetMainWnd();
  if (mfcWndPtr && ::IsWindow(mfcWndPtr->GetSafeHwnd()))
    PostMessage(mfcWndPtr->GetSafeHwnd(), MSG_SHOWWINDOW, 0, 0);
}

int ActionShowMessage::DisplayMessage(LPCWSTR text) {
  return AfxMessageBox(text);
}

BOOL ActionShowMessage::Edit(DWORD) {
  BOOL result = FALSE;
  ActionShowMessageDialog l_mfcDialog(this);
  if (l_mfcDialog.DoModal() == IDOK) {
    result = TRUE;
  }
  return result;
}
