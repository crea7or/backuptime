// Document modified at : Wednesday, November 20, 2002 11:00:31 PM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"

#include "action_show_message.h"


#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

ActionShowMessage::ActionShowMessage() : Action(TYPE_ACTION_SHOWMESSAGE) {
}

ActionShowMessage::~ActionShowMessage() {
}

EntryPointer ActionShowMessage::GetNewCopy() {
  ActionShowMessagePointer entry = new ActionShowMessage;
  *entry = *this;
  return entry;
}

BOOL ActionShowMessage::StartAction(const Job*) {
  RequestMainWindow();
  return DisplayMessage(info_) != 0;
}
