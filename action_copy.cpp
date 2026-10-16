// Document modified at : Friday, October 25, 2013 5:41:01 AM , by user : Pavel Sokolov , from computer : XPDEVELOPMENT
#include "stdafx.h"

#include "action_copy.h"

#include "items_container.h"
#include "ui/native_adapters.h"


#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

ActionCopy::ActionCopy() : Action(TYPE_ACTION_COPY) {
  m_boolUnusedOption = FALSE;
  m_dword64CopiedFiles = 0;
  m_dword64NotCopiedFiles = 0;
  m_dword64CopiedSize = 0;
}

ActionCopy::~ActionCopy() {
}

ActionCopy::ActionCopy(const ActionCopy& actionObject)  // copy
{
  *this = actionObject;
}

ActionCopy& ActionCopy::operator=(const ActionCopy& actionObject) {
  Entry::operator=(actionObject);
  AdvancedFilter::operator=(actionObject);
  m_boolUnusedOption = actionObject.m_boolUnusedOption;
  verify_contents_ = actionObject.verify_contents_;
  allow_decrypted_ = actionObject.allow_decrypted_;
  m_dword64CopiedFiles = 0;
  m_dword64NotCopiedFiles = 0;
  m_dword64CopiedSize = 0;

  m_ceSourceFolders = actionObject.m_ceSourceFolders;
  m_ceDestinationFolders = actionObject.m_ceDestinationFolders;


  return *this;
}

bool ActionCopy::Save(picojson::object& entryObject) {
  if (!Action::Save(entryObject)) {
    return false;
  }
  if (!AdvancedFilter::Save(entryObject)) {
    return false;
  }

  if (!m_ceSourceFolders.Save(entryObject, "source_folders")) {
    return false;
  }
  if (!m_ceDestinationFolders.Save(entryObject, "destination_folders")) {
    return false;
  }
  entryObject["copy_verify_contents"] = picojson::value(verify_contents_ != FALSE);
  entryObject["copy_allow_decrypted_destination"] = picojson::value(allow_decrypted_ != FALSE);

  return true;
}

bool ActionCopy::Load(picojson::object& entryObject) {
  if (!picojson::ValidateEntryFields(entryObject))
    return false;
  if (!Action::Load(entryObject)) {
    return false;
  }
  if (!AdvancedFilter::Load(entryObject)) {
    return false;
  }

  if (!m_ceSourceFolders.Load(entryObject, "source_folders")) {
    return false;
  }
  if (!m_ceDestinationFolders.Load(entryObject, "destination_folders")) {
    return false;
  }
  verify_contents_ = picojson::getBool(entryObject, "copy_verify_contents", false);
  // Preserve the historical behavior only when loading an older saved action.
  allow_decrypted_ = picojson::getBool(entryObject, "copy_allow_decrypted_destination", true);

  return true;
}

LPENTRY ActionCopy::GetNewCopy() {
  LPACTIONCOPY entryPtr = new ActionCopy;
  *entryPtr = *this;
  return entryPtr;
}

BOOL ActionCopy::StartAction(const Job* job) {
  file_ops::Operation operation(job);
  if (!operation)
    return FALSE;
  FILETIME now;
  GetSystemTimeAsFileTime(&now);
  CalculateFullBackup(&now);
  m_dword64CopiedFiles = 0;
  m_dword64NotCopiedFiles = 0;
  m_dword64CopiedSize = 0;
  const BOOL success =
      backup::engine::CopyFiles(this, NativeFolders(GetSourceFolders()), NativeFolders(GetDestinationFolders())) && !file_ops::Cancelled();
  if (success)
    UpdateValues(&now);
  if (!success)
    ReportFailure(L"");
  return success;
}
