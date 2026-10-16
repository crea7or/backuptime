// Document modified at : Wednesday, May 05, 2010 11:44:39 PM , by user : Pavel Sokolov , from computer : CREA7OR
#include "engine/stdafx.h"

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

#define ADVANCED_FILTER_VERSION 0

AdvancedFilter::AdvancedFilter() : progress_(new ProgressState) {
  only_new_and_modified_ = FALSE;

  copy_full_source_every_value_ = 0;
  copy_full_source_every_type_ = 0;

  // local, isn't storable
  next_full_backup_ = FALSE;
}

AdvancedFilter::~AdvancedFilter() {
}

AdvancedFilter::AdvancedFilter(const AdvancedFilter& action_object)  // copy
{
  *this = action_object;
}

AdvancedFilter& AdvancedFilter::operator=(const AdvancedFilter& action_object) {
  if (this == &action_object) {
    return *this;
  }
  std::shared_ptr<ProgressState> replacement(new ProgressState);
  replacement->values = action_object.ReadProgress();
  copy_full_source_every_value_ = action_object.copy_full_source_every_value_;
  copy_full_source_every_type_ = action_object.copy_full_source_every_type_;

  only_new_and_modified_ = action_object.only_new_and_modified_;
  next_full_backup_ = FALSE;
  progress_ = std::move(replacement);
  job_progress_target_.reset();

  return *this;
}

bool AdvancedFilter::Save(picojson::object& entry_object) {
  const ProgressValues progress = ReadProgress();
  entry_object["only_new_and_modified"] = picojson::value(only_new_and_modified_ ? true : false);
  entry_object["copy_full_source_every_value"] = picojson::value((int64_t)copy_full_source_every_value_);
  entry_object["copy_full_source_every_type"] = picojson::value((int64_t)copy_full_source_every_type_);
  entry_object["backups_since_full_source"] = picojson::value((int64_t)progress.backups_since_full);

  entry_object["time_of_last_backup"] = picojson::value(static_cast<int64_t>(FileTimeValue(progress.last_backup)));
  entry_object["time_of_last_full_backup"] = picojson::value(static_cast<int64_t>(FileTimeValue(progress.last_full_backup)));

  return true;
}

bool AdvancedFilter::Load(picojson::object& entry_object) {
  const int64_t interval = picojson::getInt64(entry_object, "copy_full_source_every_value", 0);
  const int64_t type = picojson::getInt64(entry_object, "copy_full_source_every_type", 0);
  const int64_t count = picojson::getInt64(entry_object, "backups_since_full_source", 0);
  ProgressValues progress;
  if (interval < 0 || interval > MAXDWORD || type < enTYPE_BACKUPS_COUNT || type > enTYPE_BACKUPS_DAYS || count < 0 || count > MAXDWORD ||
      !ReadBackupTime(entry_object, "time_of_last_backup", &progress.last_backup) ||
      !ReadBackupTime(entry_object, "time_of_last_full_backup", &progress.last_full_backup) ||
      CompareFileTime(&progress.last_full_backup, &progress.last_backup) > 0) {
    return false;
  }
  only_new_and_modified_ = picojson::getBool(entry_object, "only_new_and_modified", false) ? TRUE : FALSE;
  copy_full_source_every_value_ = static_cast<DWORD>(interval);
  copy_full_source_every_type_ = static_cast<DWORD>(type);
  progress.backups_since_full = static_cast<DWORD>(count);
  std::lock_guard<std::mutex> lock(progress_->mutex);
  progress_->values = progress;

  return true;
}

void AdvancedFilter::CalculateFullBackup(FILETIME* current_file_time) {
  const ProgressValues progress = ReadProgress();
  const uint64_t last_backup = FileTimeValue(progress.last_backup);
  const uint64_t last_full = FileTimeValue(progress.last_full_backup);
  const uint64_t now = FileTimeValue(*current_file_time);
  next_full_backup_ = !only_new_and_modified_ || last_backup <= 1;
  if (next_full_backup_ || copy_full_source_every_value_ == 0) {
    return;
  }
  // Older files lack the full-backup timestamp. Establish a reliable baseline.
  if (last_full <= 1) {
    next_full_backup_ = TRUE;
    return;
  }
  uint64_t interval_seconds = 0;
  switch (copy_full_source_every_type_) {
    case enTYPE_BACKUPS_COUNT:
      next_full_backup_ = progress.backups_since_full >= copy_full_source_every_value_;
      return;
    case enTYPE_BACKUPS_MINUTES:
      interval_seconds = uint64_t(60) * copy_full_source_every_value_;
      break;
    case enTYPE_BACKUPS_HOURS:
      interval_seconds = uint64_t(3600) * copy_full_source_every_value_;
      break;
    case enTYPE_BACKUPS_DAYS:
      interval_seconds = uint64_t(86400) * copy_full_source_every_value_;
      break;
    default:
      return;
  }
  // Divide elapsed ticks rather than multiply the interval into overflowing ticks.
  next_full_backup_ = now >= last_full && (now - last_full) / 10000000ULL >= interval_seconds;
}

void AdvancedFilter::UpdateValues(FILETIME* current_file_time) {
  PublishCompletion(progress_, *current_file_time);
  const std::shared_ptr<ProgressState> target = job_progress_target_.lock();
  if (target) {
    PublishCompletion(target, *current_file_time);
  }
}

void AdvancedFilter::PublishCompletion(const std::shared_ptr<ProgressState>& state, const FILETIME& time) {
  std::lock_guard<std::mutex> lock(state->mutex);
  ProgressValues& progress = state->values;
  if (next_full_backup_ && CompareFileTime(&time, &progress.last_full_backup) > 0) {
    progress.last_full_backup = time;
  }
  if (CompareFileTime(&time, &progress.last_backup) < 0) {
    return;
  }
  progress.last_backup = time;
  if (copy_full_source_every_value_ != 0 && copy_full_source_every_type_ == enTYPE_BACKUPS_COUNT) {
    // full backups enabled
    if (next_full_backup_) {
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
