#include "stdafx.h"

#include "file_actions.h"

#include "../items_container.h"

namespace backup {
namespace engine {
namespace {
bool RecordFailure(LPCWSTR stage, const std::wstring& path) {
  if (!file_ops::GetFailureDiagnostic().stage) {
    const DWORD error = GetLastError();
    file_ops::Fail(stage, path, error && error != ERROR_NO_MORE_FILES ? error : ERROR_INVALID_DATA);
  }
  return false;
}

bool Add(ItemsContainer* items, const Folders& folders, BOOL enumerate) {
  if (folders.empty())
    return file_ops::Fail(L"empty_folders", L"", ERROR_INVALID_PARAMETER);
  for (auto* folder : folders) {
    if (file_ops::Cancelled() || !items->AddFolder(folder, enumerate))
      return RecordFailure(enumerate ? L"source_scan" : L"destination_setup", folder ? folder->Path() : L"");
  }
  return true;
}

void Summary(Transfer* action, EventCode code, const std::wstring& path, const TransferStatistics& before, uint64_t output_bytes = 0) {
  const DWORD error = GetLastError();
  Report report{code};
  report.target = path;
  const auto after = action->Statistics();
  report.statistics = {after.copied - before.copied, after.failed - before.failed, after.bytes - before.bytes};
  report.success = report.statistics.failed == 0;
  report.output_bytes = output_bytes;
  action->ReportEvent(report);
  SetLastError(error);
}
}  // namespace

bool CopyFiles(Transfer* action, const Folders& sources, const Folders& destinations) {
  ItemsContainer input, output;
  if (!Add(&input, sources, TRUE) || !Add(&output, destinations, FALSE) || !input.ValidateDestinations(&output))
    return RecordFailure(L"copy_preflight", L"");
  bool result = true;
  for (int i = 0; i < output.GetSize(); ++i) {
    ItemRoot* target = output.GetAt(i);
    if (!target->IsReady() || !target->CreateLocaly(nullptr)) {
      RecordFailure(L"copy_target", target->GetName());
      result = false;
      continue;
    }
    const auto before = action->Statistics();
    for (int j = 0; j < input.GetSize(); ++j) {
      if (file_ops::Cancelled())
        return false;
      if (!input.GetAt(j)->ActionCopy(target, action)) {
        result = false;
        if (!target->IsAccessible())
          break;
      }
    }
    Summary(action, EventCode::copy_summary, target->GetName(), before);
  }
  return result && !file_ops::Cancelled();
}

bool DeleteFiles(Transfer* action, const Folders& sources, BOOL remove_folders, BOOL read_only) {
  ItemsContainer input;
  if (!Add(&input, sources, TRUE))
    return false;
  for (int i = 0; i < input.GetSize(); ++i) {
    if (file_ops::Cancelled())
      return false;
    const auto before = action->Statistics();
    const bool removed = input.GetAt(i)->RemoveItemsLocaly(TYPE_ITEM_FILE, read_only, action) != FALSE;
    Summary(action, EventCode::delete_summary, input.GetAt(i)->GetName(), before);
    if (!removed || (remove_folders && !input.GetAt(i)->RemoveItemsLocaly(TYPE_ITEM_FOLDER, read_only, action)))
      return false;
  }
  return !file_ops::Cancelled();
}

bool ArchiveFiles(
    Transfer* action, const Folders& sources, const Folders& destinations, const std::wstring& name, const ArchiveWriter& write) {
  ItemsContainer input, output;
  if (!write || !Add(&input, sources, TRUE) || !Add(&output, destinations, FALSE) || !input.ValidateDestinations(&output))
    return false;
  bool result = true;
  for (int i = 0; i < output.GetSize(); ++i) {
    CE7Zip archive;
    ItemRoot* target = output.GetAt(i);
    if (file_ops::Cancelled())
      return false;
    if (!target->CreateLocaly(target->GetName()) || !target->IsAccessible()) {
      RecordFailure(L"archive_target", target->GetName());
      result = false;
      continue;
    }
    std::wstring path;
    target->GetPath(&path);
    path = file_ops::Join(path, name);
    archive.SetArchiveName(path.c_str());
    archive.SetDestinationGuard(target);
    const auto before = action->Statistics();
    bool sources_ok = true;
    for (int j = 0; j < input.GetSize(); ++j) {
      if (!input.GetAt(j)->ActionZip(&archive, action))
        sources_ok = false;
    }
    if (!sources_ok) {
      result = false;
      continue;
    }
    if (!write(&archive, path.c_str()))
      return false;
    WIN32_FILE_ATTRIBUTE_DATA data = {};
    if (!GetFileAttributesExW(path.c_str(), GetFileExInfoStandard, &data))
      result = false;
    else
      Summary(action, EventCode::archive_summary, path, before, (uint64_t(data.nFileSizeHigh) << 32) | data.nFileSizeLow);
  }
  return result && !file_ops::Cancelled();
}
}  // namespace engine
}  // namespace backup
