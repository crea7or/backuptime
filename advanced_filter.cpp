// Document modified at : Wednesday, May 05, 2010 11:44:39 PM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"

#include "advanced_filter.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

#define ADVANCED_FILTER_VERSION 0

AdvancedFilter::AdvancedFilter() : progress_(new ProgressState) {
  m_boolOnlyNewAndModified = FALSE;

  m_dwordCopyFullSourceEveryValue = 0;
  m_dwordCopyFullSourceEveryType = 0;

  // internals

  // local, isn't storable
  m_boolNextFullBackup = FALSE;
}

AdvancedFilter::~AdvancedFilter() {
}

AdvancedFilter::AdvancedFilter(const AdvancedFilter& actionObject)  // copy
{
  *this = actionObject;
}

AdvancedFilter& AdvancedFilter::operator=(const AdvancedFilter& actionObject) {
  if (this == &actionObject) {
    return *this;
  }
  std::shared_ptr<ProgressState> replacement(new ProgressState);
  replacement->values = actionObject.ReadProgress();
  m_dwordCopyFullSourceEveryValue = actionObject.m_dwordCopyFullSourceEveryValue;
  m_dwordCopyFullSourceEveryType = actionObject.m_dwordCopyFullSourceEveryType;

  m_boolOnlyNewAndModified = actionObject.m_boolOnlyNewAndModified;
  m_boolNextFullBackup = FALSE;
  progress_ = std::move(replacement);
  job_progress_target_.reset();

  return *this;
}

bool AdvancedFilter::Save(picojson::object& entryObject) {
  const ProgressValues progress = ReadProgress();
  entryObject["only_new_and_modified"] = picojson::value(m_boolOnlyNewAndModified ? true : false);
  entryObject["copy_full_source_every_value"] = picojson::value((int64_t)m_dwordCopyFullSourceEveryValue);
  entryObject["copy_full_source_every_type"] = picojson::value((int64_t)m_dwordCopyFullSourceEveryType);
  entryObject["backups_since_full_source"] = picojson::value((int64_t)progress.backups_since_full);

  uint64_t fileTime = (uint64_t)progress.last_backup.dwHighDateTime << 32 || progress.last_backup.dwLowDateTime;
  entryObject["time_of_last_backup"] = picojson::value((int64_t)fileTime);

  return true;
}

bool AdvancedFilter::Load(picojson::object& entryObject) {
  m_boolOnlyNewAndModified = (BOOL)picojson::getBool(entryObject, "only_new_and_modified", false);
  m_dwordCopyFullSourceEveryValue = (DWORD)picojson::getInt64(entryObject, "copy_full_source_every_value", 0);
  m_dwordCopyFullSourceEveryType = (DWORD)picojson::getInt64(entryObject, "copy_full_source_every_type", 0);
  ProgressValues progress;
  progress.backups_since_full = (DWORD)picojson::getInt64(entryObject, "backups_since_full_source", 0);

  uint64_t fileTime = (uint64_t)picojson::getInt64(entryObject, "time_of_last_backup", 0);
  progress.last_backup.dwHighDateTime = (DWORD)(fileTime >> 32);
  progress.last_backup.dwLowDateTime = (DWORD)(fileTime & 0xFFFFFFFF);
  std::lock_guard<std::mutex> lock(progress_->mutex);
  progress_->values = progress;

  return true;
}

void AdvancedFilter::CalculateFullBackup(FILETIME* lp_stCurrentFileTime) {
  const ProgressValues progress = ReadProgress();
  DWORD l_dwordFullBackUpSeconds = 0;
  // precalculate time of next backup
  m_boolNextFullBackup = FALSE;
  if (m_dwordCopyFullSourceEveryValue != 0) {
    switch (m_dwordCopyFullSourceEveryType) {
      case enTYPE_BACKUPS_COUNT:
        if (progress.backups_since_full >= m_dwordCopyFullSourceEveryValue) {
          m_boolNextFullBackup = TRUE;
        }
        break;
      case enTYPE_BACKUPS_MINUTES:
        l_dwordFullBackUpSeconds = 1 * 60 * m_dwordCopyFullSourceEveryValue;
        break;
      case enTYPE_BACKUPS_HOURS:
        l_dwordFullBackUpSeconds = 60 * 60 * m_dwordCopyFullSourceEveryValue;
        break;
      case enTYPE_BACKUPS_DAYS:
        l_dwordFullBackUpSeconds = 3600 * 60 * m_dwordCopyFullSourceEveryValue;
        break;
    }

    if (l_dwordFullBackUpSeconds > 0) {

      CTime l_mfcTimeOfNextBackup(progress.last_backup);
      CTimeSpan l_mfcTimeSpan(l_dwordFullBackUpSeconds);
      l_mfcTimeOfNextBackup = l_mfcTimeOfNextBackup + l_mfcTimeSpan;
      CTime l_mfcTimeNow(*lp_stCurrentFileTime);
      if (l_mfcTimeOfNextBackup >= l_mfcTimeNow) {
        m_boolNextFullBackup = TRUE;
      }
    }
  }
  // precalculate time of next backup
}

void AdvancedFilter::UpdateValues(FILETIME* lp_stCurrentFileTime) {
  PublishCompletion(progress_, *lp_stCurrentFileTime);
  const std::shared_ptr<ProgressState> target = job_progress_target_.lock();
  if (target) {
    PublishCompletion(target, *lp_stCurrentFileTime);
  }
}

void AdvancedFilter::PublishCompletion(const std::shared_ptr<ProgressState>& state, const FILETIME& time) {
  std::lock_guard<std::mutex> lock(state->mutex);
  ProgressValues& progress = state->values;
  if (CompareFileTime(&time, &progress.last_backup) < 0) {
    return;
  }
  progress.last_backup = time;
  if (m_dwordCopyFullSourceEveryValue != 0 && m_dwordCopyFullSourceEveryType == enTYPE_BACKUPS_COUNT) {
    // full backups enabled
    if (m_boolNextFullBackup) {
      progress.backups_since_full = 0;
    } else {
      if (progress.backups_since_full != MAXDWORD) {
        ++progress.backups_since_full;
      }
    }
  } else {
    // full backups disabled
    progress.backups_since_full = 0;
  }
}

AdvancedFilter::ProgressValues AdvancedFilter::ReadProgress() const {
  std::lock_guard<std::mutex> lock(progress_->mutex);
  return progress_->values;
}

FILETIME AdvancedFilter::GetTimeOfLastBackup() const {
  return ReadProgress().last_backup;
}

DWORD AdvancedFilter::GetBackupsSinceFullSource() const {
  return ReadProgress().backups_since_full;
}

void AdvancedFilter::SetTimeOfLastBackup(FILETIME* file_time) {
  std::lock_guard<std::mutex> lock(progress_->mutex);
  progress_->values.last_backup = *file_time;
}

void AdvancedFilter::SetBackupsSinceFullSource(DWORD count) {
  std::lock_guard<std::mutex> lock(progress_->mutex);
  progress_->values.backups_since_full = count;
}

void AdvancedFilter::BindJobProgress(const AdvancedFilter& source) {
  job_progress_target_ = source.progress_;
}
