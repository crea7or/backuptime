#include "stdafx.h"

#include "native_reporting.h"

#include <atomic>
#include <deque>
#include <mutex>

#include "../action.h"

namespace backup {
namespace ui {
namespace {
std::mutex report_mutex;
std::deque<engine::Report> reports;
std::atomic<bool> include_files{false};
size_t dropped_reports = 0;
}  // namespace

void ConfigureNativeReports(bool value) {
  include_files = value;
}

void QueueNativeReport(const engine::Report& report) {
  if (!include_files && (report.code == engine::EventCode::copied || report.code == engine::EventCode::archived))
    return;
  const DWORD error = GetLastError();
  {
    std::lock_guard<std::mutex> lock(report_mutex);
    if (reports.size() == 4096) {
      reports.pop_front();
      ++dropped_reports;
    }
    reports.push_back(report);
  }
  SetLastError(error);
}

void DrainNativeReports(CoreObject* core) {
  if (!core)
    return;
  std::deque<engine::Report> pending;
  size_t dropped = 0;
  {
    std::lock_guard<std::mutex> lock(report_mutex);
    pending.swap(reports);
    dropped = dropped_reports;
    dropped_reports = 0;
  }
  if (dropped)
    core->GetMessages()->AddMessage(L"Backup report queue overflowed; some messages were omitted.", MICON_WARNING);
  for (const auto& report : pending) {
    CString text, format, duration;
    MessageIconType icon = MICON_INFO;
    using engine::EventCode;
    switch (report.code) {
      case EventCode::copied:
        core->GetLanguage()->GetString(LNG_MESSAGE_FILE_IS_UPDATED_SUCCESSFULLY, &format);
        text.Format(format.GetString(), report.target.c_str());
        break;
      case EventCode::archived:
        core->GetLanguage()->GetString(LNG_MESSAGE_FILE_HAS_BEEN_ADDED_TO_THE_ARCHIVE, &format);
        text.Format(format.GetString(), report.source.c_str(), report.target.c_str());
        break;
      case EventCode::copy_summary:
      case EventCode::archive_summary:
      case EventCode::delete_summary: {
        CString size;
        CEHelper::MakeBytesSizeString(&size, report.statistics.bytes);
        const WORD id = report.code == EventCode::copy_summary
                            ? LNG_MESSAGE_COPIED_TO_FILES_WITH_ERRORS_TOTAL_SIZE
                            : (report.code == EventCode::archive_summary ? LNG_MESSAGE_ARCHIVED_TO_FILES_WITH_ERRORS_TOTAL_SIZE
                                                                         : LNG_MESSAGE_DELETED_FROM_FILES_WITH_ERRORS_TOTAL_SIZE);
        core->GetLanguage()->GetString(id, &format);
        text.Format(format.GetString(), report.target.c_str(), report.statistics.copied, report.statistics.failed);
        text += L" " + size;
        if (report.code == EventCode::archive_summary) {
          CEHelper::MakeBytesSizeString(&size, report.output_bytes);
          core->GetLanguage()->GetString(LNG_MESSAGE_ARCHIVE_SIZE, &format);
          CString archive_size;
          archive_size.Format(format.GetString(), size.GetString());
          text += archive_size;
        }
        break;
      }
      case EventCode::failed:
        text.Format(L"File operation failed at %s (win32 %lu): %s -> %s",
                    report.stage.c_str(),
                    report.error,
                    report.source.c_str(),
                    report.target.c_str());
        icon = MICON_ERROR;
        break;
      case EventCode::job_started:
        core->GetLanguage()->GetString(LNG_MESSAGE_SCHEDULE_ACTIONS_STARTED, &format);
        text.Format(format.GetString(), report.source.c_str());
        break;
      case EventCode::action_finished:
        core->GetLanguage()->GetString(report.success ? LNG_MESSAGE_SCHEDULE_ACTION_COMPLETE : LNG_MESSAGE_SCHEDULE_ACTION_INCOMPLETE,
                                       &format);
        text.Format(format.GetString(), report.source.c_str(), report.target.c_str());
        icon = report.success ? MICON_DONE : MICON_FAILED;
        break;
      case EventCode::action_duration:
      case EventCode::job_duration:
        core->GetLanguage()->GetString(
            report.code == EventCode::action_duration ? LNG_MESSAGE_SCHEDULE_ACTION_TIME_SEC : LNG_MESSAGE_SCHEDULE_TIME_SEC, &format);
        CEHelper::MakeTimeSizeString(&duration, report.elapsed);
        text.Format(format.GetString(), report.source.c_str(), duration.GetString());
        break;
      case EventCode::chain_stopped:
        core->GetLanguage()->GetString(LNG_MESSAGE_REMAINING_SCHEDULED_ACTIONS_WERE_SKIPPED_BECAUSE_AN_EARLIER_ACTION, &text);
        icon = MICON_WARNING;
        break;
      case EventCode::cancelled:
        core->GetLanguage()->GetString(LNG_MESSAGE_BACKUP_CANCELLED_REMAINING_ACTIONS_WERE_SKIPPED, &text);
        icon = MICON_WARNING;
        break;
      case EventCode::job_finished:
        core->GetLanguage()->GetString(LNG_MESSAGE_SCHEDULE_ACTIONS_ENDED, &format);
        text.Format(format.GetString(), report.source.c_str());
        icon = report.success ? MICON_DONE : MICON_WARNING;
        break;
      case EventCode::worker_failed:
        text = L"Backup worker failed";
        icon = MICON_ERROR;
        break;
      default:
        continue;
    }
    core->GetMessages()->AddMessage(text, icon);
  }
}
}  // namespace ui
}  // namespace backup

void Action::ReportNative(const backup::engine::Report& report) {
  backup::ui::QueueNativeReport(report);
}
