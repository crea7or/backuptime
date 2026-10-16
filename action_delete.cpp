// Document modified at : Wednesday, February 07, 2007 01:11:36 PM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"

#include "action_delete.h"

#include "items_container.h"
#include "ui/native_adapters.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

ActionDelete::ActionDelete() : Action(TYPE_ACTION_DELETE) {
  copied_files_ = 0;
  skipped_files_ = 0;
  copied_bytes_ = 0;
  delete_folders_ = TRUE;
  delete_read_only_ = TRUE;
}

ActionDelete::~ActionDelete() {
}

bool ActionDelete::Save(picojson::object& entry_object) {
  if (!Action::Save(entry_object)) {
    return false;
  }

  entry_object["delete_folders"] = picojson::value(delete_folders_ ? true : false);
  entry_object["delete_read_only"] = picojson::value(delete_read_only_ ? true : false);

  if (!source_folders_.Save(entry_object, "source_folders")) {
    return false;
  }

  return true;
}

bool ActionDelete::Load(picojson::object& entry_object) {
  if (!Action::Load(entry_object)) {
    return false;
  }

  delete_folders_ = (BOOL)picojson::getBool(entry_object, "delete_folders", false);
  delete_read_only_ = (BOOL)picojson::getBool(entry_object, "delete_read_only", false);

  if (!source_folders_.Load(entry_object, "source_folders")) {
    return false;
  }

  return true;
}

EntryPointer ActionDelete::GetNewCopy() {
  ActionDeletePointer entry = new ActionDelete;
  *entry = *this;
  return entry;
}

BOOL ActionDelete::StartAction(const Job* job) {
  file_ops::Operation operation(job);
  if (!operation)
    return FALSE;
  copied_files_ = 0;
  skipped_files_ = 0;
  copied_bytes_ = 0;
  const BOOL success =
      backup::engine::DeleteFiles(this, NativeFolders(GetSourceFolders()), delete_folders_, delete_read_only_) ? TRUE : FALSE;
  if (!success)
    ReportFailure(L"");
  return success && !file_ops::Cancelled();
}
