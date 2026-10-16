#include "stdafx.h"

#include "action_sync.h"

#include <algorithm>
#include <cstddef>
#include <functional>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>

#include "file_operations.h"
#include "item_root.h"

ActionSync::ActionSync() {
  type_ = TYPE_ACTION_SYNC;
  Core()->GetLanguage()->GetString(LNG_ENTRY_NAMES_SYNC_FILES, &alias_);
  Core()->GetLanguage()->GetString(LNG_ENTRY_NAMES_ONE_WAY_SYNCHRONIZATION_FROM_ONE_SOURCE_FOLDER_TO_ONE, &description_);
  item_name_ = alias_;
  SetOptionOnlyNewAndModified(TRUE);
}

ActionSync::ActionSync(const ActionSync& other) : ActionSync() {
  *this = other;
}

bool ActionSync::HasSingleFolderPair() const {
  return source_folders_.GetEntriesCount() == 1 && destination_folders_.GetEntriesCount() == 1 &&
         dynamic_cast<const FilesFolder*>(source_folders_.GetEntry(0)) &&
         dynamic_cast<const FilesFolder*>(destination_folders_.GetEntry(0));
}

EntryPointer ActionSync::GetNewCopy() {
  return new ActionSync(*this);
}

bool ActionSync::Save(picojson::object& object) {
  if (!HasSingleFolderPair() || !ActionCopy::Save(object)) {
    return false;
  }
  object["sync_delete_extra"] = picojson::value(delete_extra_ != FALSE);
  object["sync_replace_read_only"] = picojson::value(replace_read_only_ != FALSE);
  return true;
}

bool ActionSync::Load(picojson::object& object) {
  ActionSync loaded;
  if (!picojson::ValidateEntryFields(object) || !loaded.ActionCopy::Load(object) || !loaded.HasSingleFolderPair()) {
    return false;
  }
  loaded.delete_extra_ = picojson::getBool(object, "sync_delete_extra", true);
  loaded.replace_read_only_ = picojson::getBool(object, "sync_replace_read_only", false);
  *this = loaded;
  return true;
}

BOOL ActionSync::StartAction(const Job* job) {
  file_ops::Operation operation(job);
  if (!operation)
    return FALSE;
  FILETIME started;
  GetSystemTimeAsFileTime(&started);
  CalculateFullBackup(&started);
  std::wstring source, target;
  bool success = false;
  statistics_ = ScanStatistics();
  if (HasSingleFolderPair()) {
    FilesFolder* settings = dynamic_cast<FilesFolder*>(GetSourceFolders()->GetEntry(0));
    FilesFolder* destination = dynamic_cast<FilesFolder*>(GetDestinationFolders()->GetEntry(0));
    if (settings && destination && file_ops::OrdinaryPath(settings->GetAlias(), &source) &&
        file_ops::OrdinaryPath(destination->GetAlias(), &target)) {
      success = backup::engine::Synchronize(
          this,
          settings,
          source,
          target,
          [this](Checkpoint point, const std::wstring& path) {
            OnCheckpoint(point, path);
          },
          &statistics_);
    }
  }
  success = success && !file_ops::Cancelled();
  if (success) {
    UpdateValues(&started);
  }
  if (!success)
    ReportFailure(source, target);
  return success ? TRUE : FALSE;
}
