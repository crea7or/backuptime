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
    TYPE_MESSAGE_ICON icon = MICON_INFO;
    using engine::EventCode;
    switch (report.code) {
      case EventCode::copied:
        core->GetLanguage()->GetString(0, 0x2d, &format);
        text.Format(format.GetString(), report.target.c_str());
        break;
      case EventCode::archived:
        core->GetLanguage()->GetString(0, 0x2e, &format);
        text.Format(format.GetString(), report.source.c_str(), report.target.c_str());
        break;
      case EventCode::copy_summary:
      case EventCode::archive_summary:
      case EventCode::delete_summary: {
        CString size;
        CEHelper::MakeBytesSizeString(&size, report.statistics.bytes);
        const BYTE id = report.code == EventCode::copy_summary ? 0x31 : (report.code == EventCode::archive_summary ? 0x32 : 0x34);
        core->GetLanguage()->GetString(0, id, &format);
        text.Format(format.GetString(), report.target.c_str(), report.statistics.copied, report.statistics.failed);
        text += L" " + size;
        if (report.code == EventCode::archive_summary) {
          CEHelper::MakeBytesSizeString(&size, report.output_bytes);
          core->GetLanguage()->GetString(0, 0x33, &format);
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
        core->GetLanguage()->GetString(0, 0x10, &format);
        text.Format(format.GetString(), report.source.c_str());
        break;
      case EventCode::action_finished:
        core->GetLanguage()->GetString(0, report.success ? 0x14 : 0x15, &format);
        text.Format(format.GetString(), report.source.c_str(), report.target.c_str());
        icon = report.success ? MICON_DONE : MICON_FAILED;
        break;
      case EventCode::action_duration:
      case EventCode::job_duration:
        core->GetLanguage()->GetString(0, report.code == EventCode::action_duration ? 0x2b : 0x2c, &format);
        CEHelper::MakeTimeSizeString(&duration, report.elapsed);
        text.Format(format.GetString(), report.source.c_str(), duration.GetString());
        break;
      case EventCode::chain_stopped:
        core->GetLanguage()->GetString(0, 0x35, &text);
        icon = MICON_WARNING;
        break;
      case EventCode::cancelled:
        core->GetLanguage()->GetString(0, 0x37, &text);
        icon = MICON_WARNING;
        break;
      case EventCode::job_finished:
        core->GetLanguage()->GetString(0, 0x11, &format);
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
