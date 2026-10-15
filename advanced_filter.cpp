// Document modified at : Wednesday, May 05, 2010 11:44:39 PM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"

#include "advanced_filter.h"

namespace {
uint64_t FileTimeValue(const FILETIME& time) {
  return (uint64_t(time.dwHighDateTime) << 32) | time.dwLowDateTime;
}

bool ReadBackupTime(picojson::object& object, const char* key, FILETIME* time) {
  const int64_t value = picojson::getInt64(object, key, 0);
  if (value < 0) {
    return false;
  }
  // Previous releases stored logical OR, so their 0/1 values carry no timestamp.
  const uint64_t timestamp = value <= 1 ? 0 : static_cast<uint64_t>(value);
  time->dwHighDateTime = static_cast<DWORD>(timestamp >> 32);
  time->dwLowDateTime = static_cast<DWORD>(timestamp);
  SYSTEMTIME validated;
  return timestamp == 0 || FileTimeToSystemTime(time, &validated) != FALSE;
}
}  // namespace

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

  entryObject["time_of_last_backup"] = picojson::value(static_cast<int64_t>(FileTimeValue(progress.last_backup)));
  entryObject["time_of_last_full_backup"] = picojson::value(static_cast<int64_t>(FileTimeValue(progress.last_full_backup)));

  return true;
}

bool AdvancedFilter::Load(picojson::object& entryObject) {
  const int64_t interval = picojson::getInt64(entryObject, "copy_full_source_every_value", 0);
  const int64_t type = picojson::getInt64(entryObject, "copy_full_source_every_type", 0);
  const int64_t count = picojson::getInt64(entryObject, "backups_since_full_source", 0);
  ProgressValues progress;
  if (interval < 0 || interval > MAXDWORD || type < enTYPE_BACKUPS_COUNT || type > enTYPE_BACKUPS_DAYS || count < 0 || count > MAXDWORD ||
      !ReadBackupTime(entryObject, "time_of_last_backup", &progress.last_backup) ||
      !ReadBackupTime(entryObject, "time_of_last_full_backup", &progress.last_full_backup) ||
      CompareFileTime(&progress.last_full_backup, &progress.last_backup) > 0) {
    return false;
  }
  m_boolOnlyNewAndModified = picojson::getBool(entryObject, "only_new_and_modified", false) ? TRUE : FALSE;
  m_dwordCopyFullSourceEveryValue = static_cast<DWORD>(interval);
  m_dwordCopyFullSourceEveryType = static_cast<DWORD>(type);
  progress.backups_since_full = static_cast<DWORD>(count);
  std::lock_guard<std::mutex> lock(progress_->mutex);
  progress_->values = progress;

  return true;
}

void AdvancedFilter::CalculateFullBackup(FILETIME* lp_stCurrentFileTime) {
  const ProgressValues progress = ReadProgress();
  const uint64_t last_backup = FileTimeValue(progress.last_backup);
  const uint64_t last_full = FileTimeValue(progress.last_full_backup);
  const uint64_t now = FileTimeValue(*lp_stCurrentFileTime);
  m_boolNextFullBackup = !m_boolOnlyNewAndModified || last_backup <= 1;
  if (m_boolNextFullBackup || m_dwordCopyFullSourceEveryValue == 0) {
    return;
  }
  // Older files lack the full-backup timestamp. Establish a reliable baseline.
  if (last_full <= 1) {
    m_boolNextFullBackup = TRUE;
    return;
  }
  uint64_t interval_seconds = 0;
  switch (m_dwordCopyFullSourceEveryType) {
    case enTYPE_BACKUPS_COUNT:
      m_boolNextFullBackup = progress.backups_since_full >= m_dwordCopyFullSourceEveryValue;
      return;
    case enTYPE_BACKUPS_MINUTES:
      interval_seconds = uint64_t(60) * m_dwordCopyFullSourceEveryValue;
      break;
    case enTYPE_BACKUPS_HOURS:
      interval_seconds = uint64_t(3600) * m_dwordCopyFullSourceEveryValue;
      break;
    case enTYPE_BACKUPS_DAYS:
      interval_seconds = uint64_t(86400) * m_dwordCopyFullSourceEveryValue;
      break;
    default:
      return;
  }
  // Divide elapsed ticks rather than multiply the interval into overflowing ticks.
  m_boolNextFullBackup = now >= last_full && (now - last_full) / 10000000ULL >= interval_seconds;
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
  if (m_boolNextFullBackup && CompareFileTime(&time, &progress.last_full_backup) > 0) {
    progress.last_full_backup = time;
  }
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

AdvancedFilter::ProgressBinding AdvancedFilter::CaptureProgress() const {
  ProgressBinding binding;
  binding.state_ = progress_;
  binding.job_target_ = job_progress_target_;
  return binding;
}

void AdvancedFilter::RestoreProgress(const ProgressBinding& binding) {
  if (binding.state_) {
    progress_ = binding.state_;
    job_progress_target_ = binding.job_target_;
  }
}
