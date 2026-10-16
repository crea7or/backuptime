// Document modified at : Wednesday, May 05, 2010 11:44:17 PM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include <Windows.h>

#include <memory>
#include <mutex>

#include "picojson_utils.h"

enum TYPE_FULL_BACKUPS_AFTER {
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

  AdvancedFilter& operator=(const AdvancedFilter& l_ceAdvancedFilter);
  AdvancedFilter(const AdvancedFilter& l_ceAdvancedFilter);

  void SetOptionOnlyNewAndModified(const BOOL l_boolOnlyNewAndModified) {
    m_boolOnlyNewAndModified = l_boolOnlyNewAndModified;
  }

  void SetOptionCopyFullSourceEveryValue(const DWORD l_dwordCopyFullSourceEveryValue) {
    m_dwordCopyFullSourceEveryValue = l_dwordCopyFullSourceEveryValue;
  }

  void SetOptionCopyFullSourceEveryType(const DWORD l_dwordCopyFullSourceEveryType) {
    m_dwordCopyFullSourceEveryType = l_dwordCopyFullSourceEveryType;
  }

  BOOL GetOptionOnlyNewAndModified() {
    return m_boolOnlyNewAndModified;
  }

  DWORD GetOptionCopyFullSourceEveryValue() {
    return m_dwordCopyFullSourceEveryValue;
  }

  DWORD GetOptionCopyFullSourceEveryType() {
    return m_dwordCopyFullSourceEveryType;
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

  void CalculateFullBackup(FILETIME* lp_stCurrentFileTime);
  void UpdateValues(FILETIME* lp_stCurrentFileTime);

  BOOL DoFullBackup() {
    return m_boolNextFullBackup;
  }

  void SetTimeOfLastBackup(FILETIME* file_time);
  void SetBackupsSinceFullSource(DWORD count);

  virtual bool Save(picojson::object& entryObject);
  virtual bool Load(picojson::object& entryObject);

 protected:

  BOOL m_boolOnlyNewAndModified;
  DWORD m_dwordCopyFullSourceEveryValue;
  DWORD m_dwordCopyFullSourceEveryType;

  // local, precalculated value
  BOOL m_boolNextFullBackup;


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

typedef AdvancedFilter* LPADVANCEDFILTER;
