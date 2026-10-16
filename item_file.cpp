// Document modified at : Thursday, November 07, 2013 9:48:44 PM , by user : Pavel Sokolov , from computer: XPDEVELOPMENT
// CEItemFile.cpp: implementation of the CEItemFile class.
#include "engine/stdafx.h"

#include "item_file.h"

#include "engine/native_helpers.h"
#include "item_root.h"

ItemFile::ItemFile(ItemFolder* parent_item_folder) : Item(parent_item_folder) {
  type_ = TYPE_ITEM_FILE;
}

ItemFile::~ItemFile() {
}

BOOL ItemFile::ActionCopy(ItemRoot* destination, backup::engine::Transfer* action) {
  std::wstring source_path, target_path;
  GetPath(&source_path);
  GetPathByRoot(&target_path, destination);
  WIN32_FIND_DATA source = {};
  if (!backup::engine::Status(source_path.c_str(), &source) || (source.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) {
    action->CountFileNotCopied();
    file_ops::Fail(L"copy_source_status", source_path);
    action->ReportFailure(source_path);
    return FALSE;
  }
  std::wstring parent;
  const bool result = file_ops::Parent(target_path.c_str(), &parent) && file_ops::EnsureDirectory(parent, destination) &&
                      file_ops::CopyRegular(
                          source_path.c_str(),
                          target_path.c_str(),
                          GetSnapshot(),
                          action->Options().only_changed && !action->Options().full_backup,
                          TRUE,
                          destination,
                          [action](file_ops::Checkpoint point, const std::wstring& path) {
                            action->OnFileCheckpoint(point, path);
                          },
                          true,
                          action->Options().verify_contents != FALSE,
                          action->Options().allow_decrypted != FALSE);
  if (result) {
    action->CountFileCopied();
    action->AddCopiedSize((uint64_t(source.nFileSizeHigh) << 32) | source.nFileSizeLow);
    action->ReportEvent({backup::engine::EventCode::copied, source_path, target_path});
  } else {
    action->CountFileNotCopied();
    action->ReportFailure(source_path, target_path);
  }
  return result;
}

BOOL ItemFile::ActionZip(const ArchivePointer archive, backup::engine::Transfer* action) {
  BOOL result = TRUE, zip_file = TRUE;
  std::wstring full_file_name, short_file_name, error_text, temporary_text;
  GetPath(&full_file_name);
  GetRelativePath(&short_file_name);

  WIN32_FIND_DATA source = {};
  if (!backup::engine::Status(full_file_name.c_str(), &source) || (source.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) {
    action->CountFileNotCopied();
    file_ops::Fail(L"archive_source_status", full_file_name);
    action->ReportFailure(full_file_name);
    return FALSE;
  }

  // only new or modified?
  if (action->Options().only_changed) {
    const FILETIME last_backup = action->Options().last_backup;
    if (CompareFileTime(&source.ftLastWriteTime, &last_backup) < 0) {
      // file is not so new
      // maybe a full backup?
      zip_file = action->Options().full_backup;
    }
  }

  if (zip_file) {
    result = archive->AddFileToArchive(short_file_name.c_str(), full_file_name.c_str());

    if (result) {
      // Stats
      action->CountFileCopied();
      action->AddCopiedSize((uint64_t(source.nFileSizeHigh) << 32) | source.nFileSizeLow);
      // Stats

      action->ReportEvent({backup::engine::EventCode::archived, full_file_name, archive->GetArchiveName()});
    } else {
      // Stats
      action->CountFileNotCopied();
      // Stats

      action->ReportFailure(full_file_name);
    }
  }

  return result;
}

BOOL ItemFile::RemoveLocaly(BOOL remove_read_only, backup::engine::Transfer* action_delete) {
  std::wstring path;
  GetPath(&path);
  const BY_HANDLE_FILE_INFORMATION* snapshot = GetSnapshot();
  const DWORD64 size = snapshot ? (DWORD64(snapshot->nFileSizeHigh) << 32) | snapshot->nFileSizeLow : 0;
  const BOOL result =
      snapshot && file_ops::DeleteSnapshot(
                      path.c_str(), *snapshot, remove_read_only, [action_delete](file_ops::Checkpoint point, const std::wstring& name) {
                        action_delete->OnFileCheckpoint(point, name);
                      });
  // stats
  if (result) {
    action_delete->CountFileCopied();
    action_delete->AddCopiedSize(size);
  } else {
    action_delete->CountFileNotCopied();
    action_delete->ReportFailure(path);
  }
  // stats

  return result;
}
