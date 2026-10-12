// Document modified at : Thursday, May 13, 2010 9:19:10 PM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"

#include "action_execute.h"

#include "action_execute_dialog.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

ActionExecute::ActionExecute() : Action(TYPE_ACTION_EXECUTE) {
}

ActionExecute::~ActionExecute() {
}

LPCWSTR ActionExecute::GetArguments() {
  return m_csArguments.c_str();
}

void ActionExecute::SetArguments(LPCWSTR arguments) {
  m_csArguments = arguments;
}

bool ActionExecute::Save(picojson::object& entryObject) {
  if (!Action::Save(entryObject)) {
    return false;
  }

  if (m_csArguments.length() > 0) {
    entryObject["arguments"] = picojson::value(StringUtils::ToUtf8(m_csArguments));
  }

  return true;
}

bool ActionExecute::Load(picojson::object& entryObject) {
  if (!Action::Load(entryObject)) {
    return false;
  }

  m_csArguments = picojson::getWstring(entryObject, "arguments", L"").c_str();

  return true;
}

LPENTRY ActionExecute::GetNewCopy() {
  LPACTIONEXECUTE entryPtr = new ActionExecute;
  *entryPtr = *this;
  return entryPtr;
}

BOOL ActionExecute::StartAction(const Job*) {
  if (reinterpret_cast<INT_PTR>(LaunchProcess()) <= 32) {
    Core()->GetMessages()->AddMessage(L"Process action could not start: " + info, MICON_ERROR);
    return FALSE;
  }
  return TRUE;
}

HINSTANCE ActionExecute::LaunchProcess() {
  return ShellExecute(nullptr, L"open", info, m_csArguments.c_str(), nullptr, SW_SHOWNORMAL);
}

BOOL ActionExecute::Edit(DWORD) {
  BOOL result = FALSE;
  ActionExecuteDialog l_mfcDialog(this);
  if (l_mfcDialog.DoModal() == IDOK) {
    result = TRUE;
  }
  return result;
}
