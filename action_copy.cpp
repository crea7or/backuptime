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
  unused_option_ = FALSE;
  copied_files_ = 0;
  skipped_files_ = 0;
  copied_bytes_ = 0;
}

ActionCopy::~ActionCopy() {
}

ActionCopy::ActionCopy(const ActionCopy& action_object)  // copy
{
  *this = action_object;
}

ActionCopy& ActionCopy::operator=(const ActionCopy& action_object) {
  Entry::operator=(action_object);
  AdvancedFilter::operator=(action_object);
  unused_option_ = action_object.unused_option_;
  verify_contents_ = action_object.verify_contents_;
  allow_decrypted_ = action_object.allow_decrypted_;
  copied_files_ = 0;
  skipped_files_ = 0;
  copied_bytes_ = 0;

  source_folders_ = action_object.source_folders_;
  destination_folders_ = action_object.destination_folders_;


  return *this;
}

bool ActionCopy::Save(picojson::object& entry_object) {
  if (!Action::Save(entry_object)) {
    return false;
  }
  if (!AdvancedFilter::Save(entry_object)) {
    return false;
  }

  if (!source_folders_.Save(entry_object, "source_folders")) {
    return false;
  }
  if (!destination_folders_.Save(entry_object, "destination_folders")) {
    return false;
  }
  entry_object["copy_verify_contents"] = picojson::value(verify_contents_ != FALSE);
  entry_object["copy_allow_decrypted_destination"] = picojson::value(allow_decrypted_ != FALSE);

  return true;
}

bool ActionCopy::Load(picojson::object& entry_object) {
  if (!picojson::ValidateEntryFields(entry_object))
    return false;
  if (!Action::Load(entry_object)) {
    return false;
  }
  if (!AdvancedFilter::Load(entry_object)) {
    return false;
  }

  if (!source_folders_.Load(entry_object, "source_folders")) {
    return false;
  }
  if (!destination_folders_.Load(entry_object, "destination_folders")) {
    return false;
  }
  verify_contents_ = picojson::getBool(entry_object, "copy_verify_contents", false);
  // Preserve the historical behavior only when loading an older saved action.
  allow_decrypted_ = picojson::getBool(entry_object, "copy_allow_decrypted_destination", true);

  return true;
}

EntryPointer ActionCopy::GetNewCopy() {
  ActionCopyPointer entry = new ActionCopy;
  *entry = *this;
  return entry;
}

BOOL ActionCopy::StartAction(const Job* job) {
  file_ops::Operation operation(job);
  if (!operation)
    return FALSE;
  FILETIME now;
  GetSystemTimeAsFileTime(&now);
  CalculateFullBackup(&now);
  copied_files_ = 0;
  skipped_files_ = 0;
  copied_bytes_ = 0;
  const BOOL success =
      backup::engine::CopyFiles(this, NativeFolders(GetSourceFolders()), NativeFolders(GetDestinationFolders())) && !file_ops::Cancelled();
  if (success)
    UpdateValues(&now);
  if (!success)
    ReportFailure(L"");
  return success;
}
