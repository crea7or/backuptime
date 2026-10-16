// Document modified at : Thursday, November 07, 2013 9:48:44 PM , by user : Pavel Sokolov , from computer: XPDEVELOPMENT
// CEItemFile.cpp: implementation of the CEItemFile class.
#include "engine/stdafx.h"

#include "item_file.h"

#include "engine/native_helpers.h"
#include "item_root.h"

ItemFile::ItemFile(ItemFolder* lp_ceParentItemFolder) : Item(lp_ceParentItemFolder) {
  m_enType = TYPE_ITEM_FILE;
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

BOOL ItemFile::ActionZip(const LP7ZIP lp_ce7ZipFile, backup::engine::Transfer* lp_ceAction) {
  BOOL result = TRUE, l_boolZipFile = TRUE;
  std::wstring l_csFullFileName, l_csShortFileName, l_csError, l_csTemp;
  GetPath(&l_csFullFileName);
  GetRelativePath(&l_csShortFileName);

  WIN32_FIND_DATA source = {};
  if (!backup::engine::Status(l_csFullFileName.c_str(), &source) || (source.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) {
    lp_ceAction->CountFileNotCopied();
    file_ops::Fail(L"archive_source_status", l_csFullFileName);
    lp_ceAction->ReportFailure(l_csFullFileName);
    return FALSE;
  }

  // only new or modified?
  if (lp_ceAction->Options().only_changed) {
    const FILETIME last_backup = lp_ceAction->Options().last_backup;
    if (CompareFileTime(&source.ftLastWriteTime, &last_backup) < 0) {
      // file is not so new
      // maybe a full backup?
      l_boolZipFile = lp_ceAction->Options().full_backup;
    }
  }

  if (l_boolZipFile) {
    result = lp_ce7ZipFile->AddFileToArchive(l_csShortFileName.c_str(), l_csFullFileName.c_str());

    if (result) {
      // Stats
      lp_ceAction->CountFileCopied();
      lp_ceAction->AddCopiedSize((uint64_t(source.nFileSizeHigh) << 32) | source.nFileSizeLow);
      // Stats

      lp_ceAction->ReportEvent({backup::engine::EventCode::archived, l_csFullFileName, lp_ce7ZipFile->GetArchiveName()});
    } else {
      // Stats
      lp_ceAction->CountFileNotCopied();
      // Stats

      lp_ceAction->ReportFailure(l_csFullFileName);
    }
  }

  return result;
}

BOOL ItemFile::RemoveLocaly(BOOL l_boolRemoveReadOnly, backup::engine::Transfer* lp_ceActionDelete) {
  std::wstring path;
  GetPath(&path);
  const BY_HANDLE_FILE_INFORMATION* snapshot = GetSnapshot();
  const DWORD64 l_dword64Size = snapshot ? (DWORD64(snapshot->nFileSizeHigh) << 32) | snapshot->nFileSizeLow : 0;
  const BOOL result =
      snapshot &&
      file_ops::DeleteSnapshot(
          path.c_str(), *snapshot, l_boolRemoveReadOnly, [lp_ceActionDelete](file_ops::Checkpoint point, const std::wstring& name) {
            lp_ceActionDelete->OnFileCheckpoint(point, name);
          });
  // stats
  if (result) {
    lp_ceActionDelete->CountFileCopied();
    lp_ceActionDelete->AddCopiedSize(l_dword64Size);
  } else {
    lp_ceActionDelete->CountFileNotCopied();
    lp_ceActionDelete->ReportFailure(path);
  }
  // stats

  return result;
}
