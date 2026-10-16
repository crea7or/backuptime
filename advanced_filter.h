// Document modified at : Wednesday, May 05, 2010 11:44:17 PM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include <Windows.h>

#include <memory>
#include <mutex>

#include "picojson_utils.h"

enum FullBackupInterval {
  enTYPE_BACKUPS_COUNT = 0,
  enTYPE_BACKUPS_MINUTES = 1,
  enTYPE_BACKUPS_HOURS = 2,
  enTYPE_BACKUPS_DAYS = 3,
};

class AdvancedFilter {
  struct ProgressState;

 public:

  AdvancedFilter();
  virtual ~AdvancedFilter();

  AdvancedFilter& operator=(const AdvancedFilter& advanced_filter);
  AdvancedFilter(const AdvancedFilter& advanced_filter);

  void SetOptionOnlyNewAndModified(const BOOL only_new_and_modified) {
    only_new_and_modified_ = only_new_and_modified;
  }

  void SetOptionCopyFullSourceEveryValue(const DWORD copy_full_source_every_value) {
    copy_full_source_every_value_ = copy_full_source_every_value;
  }

  void SetOptionCopyFullSourceEveryType(const DWORD copy_full_source_every_type) {
    copy_full_source_every_type_ = copy_full_source_every_type;
  }

  BOOL GetOptionOnlyNewAndModified() {
    return only_new_and_modified_;
  }

  DWORD GetOptionCopyFullSourceEveryValue() {
    return copy_full_source_every_value_;
  }

  DWORD GetOptionCopyFullSourceEveryType() {
    return copy_full_source_every_type_;
  }

  DWORD GetBackupsSinceFullSource() const;
  FILETIME GetTimeOfLastBackup() const;

  // Ordinary copies own independent progress. Only job snapshots publish
  // completion to the originating action, whose lifetime is not extended.
  void BindJobProgress(const AdvancedFilter& source);

  // Explicit editor-only binding: retain live progress across configuration
  // replacement. Ordinary copies and job snapshots still have independent state.
  class ProgressBinding {
   public:

    bool operator==(const ProgressBinding& other) const {
      return state_ == other.state_;
    }

   private:

    friend class AdvancedFilter;
    std::shared_ptr<ProgressState> state_;
    std::weak_ptr<ProgressState> job_target_;
  };

  ProgressBinding CaptureProgress() const;
  void RestoreProgress(const ProgressBinding& binding);

  void CalculateFullBackup(FILETIME* current_file_time);
  void UpdateValues(FILETIME* current_file_time);

  BOOL DoFullBackup() {
    return next_full_backup_;
  }

  void SetTimeOfLastBackup(FILETIME* file_time);
  void SetBackupsSinceFullSource(DWORD count);

  virtual bool Save(picojson::object& entry_object);
  virtual bool Load(picojson::object& entry_object);

 protected:

  BOOL only_new_and_modified_;
  DWORD copy_full_source_every_value_;
  DWORD copy_full_source_every_type_;

  // local, precalculated value
  BOOL next_full_backup_;


 private:

  struct ProgressValues {
    FILETIME last_backup = {};
    FILETIME last_full_backup = {};
    DWORD backups_since_full = 0;
  };

  struct ProgressState {
    std::mutex mutex;
    ProgressValues values;
  };

  ProgressValues ReadProgress() const;
  void PublishCompletion(const std::shared_ptr<ProgressState>& state, const FILETIME& time);
  std::shared_ptr<ProgressState> progress_;
  std::weak_ptr<ProgressState> job_progress_target_;
};

using AdvancedFilterPointer = AdvancedFilter*;
