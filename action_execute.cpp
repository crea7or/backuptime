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
  return arguments_.c_str();
}

void ActionExecute::SetArguments(LPCWSTR arguments) {
  arguments_ = arguments;
}

bool ActionExecute::Save(picojson::object& entry_object) {
  if (!Action::Save(entry_object)) {
    return false;
  }

  if (arguments_.length() > 0) {
    entry_object["arguments"] = picojson::value(StringUtils::ToUtf8(arguments_));
  }

  return true;
}

bool ActionExecute::Load(picojson::object& entry_object) {
  if (!Action::Load(entry_object)) {
    return false;
  }

  arguments_ = picojson::getWstring(entry_object, "arguments", L"").c_str();

  return true;
}

EntryPointer ActionExecute::GetNewCopy() {
  ActionExecutePointer entry = new ActionExecute;
  *entry = *this;
  return entry;
}

BOOL ActionExecute::StartAction(const Job*) {
  const INT_PTR launched = reinterpret_cast<INT_PTR>(LaunchProcess());
  if (launched <= 32) {
    backup::engine::Report report{backup::engine::EventCode::failed};
    report.source = info_.GetString();
    report.stage = L"process_start";
    report.error = launched ? static_cast<DWORD>(launched) : ERROR_GEN_FAILURE;
    ReportNative(report);
    return FALSE;
  }
  return TRUE;
}
