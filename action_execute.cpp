// Document modified at : Thursday, May 13, 2010 9:19:10 PM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"

#include "action_execute.h"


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
  const INT_PTR launched = reinterpret_cast<INT_PTR>(LaunchProcess());
  if (launched <= 32) {
    backup::engine::Report report{backup::engine::EventCode::failed};
    report.source = info.GetString();
    report.stage = L"process_start";
    report.error = launched ? static_cast<DWORD>(launched) : ERROR_GEN_FAILURE;
    ReportNative(report);
    return FALSE;
  }
  return TRUE;
}
