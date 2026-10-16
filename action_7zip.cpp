// Document modified at : Tuesday, May 04, 2010 3:19:58 AM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"

#include "action_7zip.h"

#include "7zip/CE7Zip.h"
#include "engine/runtime.h"
#include "items_container.h"
#include "ui/native_adapters.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

Action7zip::Action7zip() : Action(TYPE_ACTION_7ZIP) {
  copied_files_ = 0;
  skipped_files_ = 0;
  copied_bytes_ = 0;
}

Action7zip::~Action7zip() {
}

Action7zip::Action7zip(const Action7zip& action_object)  // copy
{
  *this = action_object;
}

Action7zip& Action7zip::operator=(const Action7zip& action_object) {
  Entry::operator=(action_object);
  AdvancedFilter::operator=(action_object);
  copied_files_ = 0;
  skipped_files_ = 0;
  copied_bytes_ = 0;

  source_folders_ = action_object.source_folders_;
  destination_folders_ = action_object.destination_folders_;

  return *this;
}

bool Action7zip::Save(picojson::object& entry_object) {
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

  return true;
}

bool Action7zip::Load(picojson::object& entry_object) {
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

  return true;
}

EntryPointer Action7zip::GetNewCopy() {
  Action7zipPointer entry = new Action7zip;
  *entry = *this;
  return entry;
}

BOOL Action7zip::StartAction(const Job* job) {
  file_ops::Operation operation(job);
  if (!operation)
    return FALSE;
  FILETIME now;
  GetSystemTimeAsFileTime(&now);
  CalculateFullBackup(&now);
  std::wstring name;
  if (!backup::engine::FormatArchiveName(info_.GetString(), &name))
    return FALSE;
  copied_files_ = skipped_files_ = copied_bytes_ = 0;
  const BOOL copied = backup::engine::ArchiveFiles(
      this, NativeFolders(GetSourceFolders()), NativeFolders(GetDestinationFolders()), name, [this](CE7Zip* archive, LPCWSTR path) {
        return WriteArchive(archive, path);
      });
  const BOOL success = copied && !file_ops::Cancelled();
  if (success)
    UpdateValues(&now);
  if (!success)
    ReportFailure(L"");
  return success;
}

BOOL Action7zip::WriteArchive(CE7Zip* archive, LPCWSTR path) {
  return archive->CloseArhive(path);
}
