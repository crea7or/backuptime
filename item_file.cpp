// Document modified at : Thursday, November 07, 2013 9:48:44 PM , by user : Pavel Sokolov , from computer: XPDEVELOPMENT
// CEItemFile.cpp: implementation of the CEItemFile class.
#include "stdafx.h"

#include "item_file.h"

#include "item_root.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

ItemFile::ItemFile(ItemFolder* lp_ceParentItemFolder) : Item(lp_ceParentItemFolder) {
  m_enType = TYPE_ITEM_FILE;
}

ItemFile::~ItemFile() {
}

BOOL ItemFile::ActionCopy(ItemRoot* destination, LPACTIONCOPY action) {
  CString source_path, target_path;
  GetPath(&source_path);
  GetPathByRoot(&target_path, destination);
  WIN32_FIND_DATA source = {};
  WIN32_FIND_DATA target = {};
  if (!CEFile::GetStatus(source_path, &source) || (source.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) {
    action->CountFileNotCopied();
    Core()->GetMessages()->AddMessage(L"Backup source file could not be read: " + source_path, MICON_ERROR);
    return FALSE;
  }
  const BOOL target_exists = CEFile::GetStatus(target_path, &target);
  const DWORD target_error = GetLastError();
  if ((!target_exists && target_error != ERROR_FILE_NOT_FOUND && target_error != ERROR_PATH_NOT_FOUND) ||
      (target_exists && (target.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)))) {
    action->CountFileNotCopied();
    Core()->GetMessages()->AddMessage(L"Backup destination file could not be used: " + target_path, MICON_ERROR);
    return FALSE;
  }
  DWORD resolution = 1;
  if (target.dwFileAttributes & (FILE_ATTRIBUTE_OFFLINE | FILE_ATTRIBUTE_RECALL_ON_DATA_ACCESS)) {
    resolution = 10000000;
  }
  // Verify the actual destination before skipping. A new destination, a missing
  // file or a changed size must be copied even when the source predates the last
  // backup. Check fresh metadata rather than the enumeration snapshot.
  if (target_exists && action->GetOptionOnlyNewAndModified() && !action->DoFullBackup() && source.nFileSizeHigh == target.nFileSizeHigh &&
      source.nFileSizeLow == target.nFileSizeLow && CEFile::IsSameFileTime(&source.ftLastWriteTime, &target.ftLastWriteTime, resolution)) {
    return TRUE;
  }
  const DWORD original_attributes = target.dwFileAttributes;
  const BOOL fix_attributes = target_exists && (original_attributes & (FILE_ATTRIBUTE_READONLY | FILE_ATTRIBUTE_HIDDEN));
  BOOL result = destination->CreateLocaly(nullptr);
  if (result && fix_attributes) {
    result = CEFile::SetFileAttributes(target_path, original_attributes & ~(FILE_ATTRIBUTE_READONLY | FILE_ATTRIBUTE_HIDDEN));
  }
  if (result) {
    if (source.dwFileAttributes & (FILE_ATTRIBUTE_REPARSE_POINT | FILE_ATTRIBUTE_SPARSE_FILE)) {
      result = CEFile::ApiCopy(source_path, target_path);
      // Attribute-copy handles follow links. Native copying already preserves
      // the link; do not subsequently write through it to its target.
      if (result && !(source.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT)) {
        result = CEFile::CopyFileAttributes(source_path, target_path);
      }
    } else {
      result = CEFile::ShellCopy(source_path, target_path);
    }
  }
  if (result) {
    action->CountFileCopied();
    action->AddCopiedSize((uint64_t(source.nFileSizeHigh) << 32) | source.nFileSizeLow);
    if (Core()->GetSystemSet()->includeCopiedFilesInLog) {
      CString format, message;
      Core()->GetLanguage()->GetString(0x00, 0x2D, &format);
      message.Format(format.GetString(), target_path.GetString());
      Core()->GetMessages()->AddMessage(message, MICON_INFO);
    }
  } else {
    action->CountFileNotCopied();
    if (fix_attributes) {
      CEFile::SetFileAttributes(target_path, original_attributes);
    }
    CString format, error;
    Core()->GetLanguage()->GetString(0x00, 0x18, &format);
    error.Format(format.GetString(), source_path.GetString(), target_path.GetString());
    Core()->GetMessages()->AddMessage(error, MICON_ERROR);
  }
  return result;
}

BOOL ItemFile::ActionZip(const LP7ZIP lp_ce7ZipFile, LPACTION7ZIP lp_ceAction) {
  BOOL result = TRUE, l_boolZipFile = TRUE;
  CString l_csFullFileName, l_csShortFileName, l_csError, l_csTemp;
  GetPath(&l_csFullFileName);
  GetRelativePath(&l_csShortFileName);

  WIN32_FIND_DATA source = {};
  if (!CEFile::GetStatus(l_csFullFileName, &source) || (source.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) {
    lp_ceAction->CountFileNotCopied();
    Core()->GetMessages()->AddMessage(L"Archive source file could not be read: " + l_csFullFileName, MICON_ERROR);
    return FALSE;
  }

  // only new or modified?
  if (lp_ceAction->GetOptionOnlyNewAndModified()) {
    const FILETIME last_backup = lp_ceAction->GetTimeOfLastBackup();
    if (CompareFileTime(&source.ftLastWriteTime, &last_backup) < 0) {
      // file is not so new
      // maybe a full backup?
      l_boolZipFile = lp_ceAction->DoFullBackup();
    }
  }

  if (l_boolZipFile) {
    result = lp_ce7ZipFile->AddFileToArchive(l_csShortFileName, l_csFullFileName);

    if (result) {
      // Stats
      lp_ceAction->CountFileCopied();
      lp_ceAction->AddCopiedSize((uint64_t(source.nFileSizeHigh) << 32) | source.nFileSizeLow);
      // Stats

      if (Core()->GetSystemSet()->includeCopiedFilesInLog) {
        Core()->GetLanguage()->GetString(0x00, 0x2E, &l_csTemp);
        l_csError.Format(l_csTemp.GetString(), l_csFullFileName.GetString(), lp_ce7ZipFile->GetArchiveName());
        Core()->GetMessages()->AddMessage(l_csError, MICON_INFO);
      }
    } else {
      // Stats
      lp_ceAction->CountFileNotCopied();
      // Stats

      //
      Core()->GetLanguage()->GetString(0x00, 0x20, &l_csTemp);
      l_csError.Format(l_csTemp.GetString(), l_csFullFileName.GetString());
      Core()->GetMessages()->AddMessage(l_csError, MICON_ERROR);
    }
  }

  return result;
}

BOOL ItemFile::RemoveLocaly(BOOL l_boolRemoveReadOnly, LPACTIONDELETE lp_ceActionDelete) {
  BOOL result;
  CString l_csFullFileName;
  GetPath(&l_csFullFileName);
  DWORD l_dwordAttr;
  if (l_boolRemoveReadOnly) {
    l_dwordAttr = CEFile::GetFileAttributes(l_csFullFileName);
    if ((l_dwordAttr & FILE_ATTRIBUTE_READONLY) > 0) {
      l_dwordAttr ^= FILE_ATTRIBUTE_READONLY;
      CEFile::SetFileAttributes(l_csFullFileName, l_dwordAttr);
    }
  }

  DWORD64 l_dword64Size = 0;
  CEFile::GetLength(l_csFullFileName, &l_dword64Size);
  result = CEFile::Remove(l_csFullFileName);

  // stats
  if (result) {
    lp_ceActionDelete->CountFileCopied();
    lp_ceActionDelete->AddCopiedSize(l_dword64Size);
  } else {
    lp_ceActionDelete->CountFileNotCopied();
  }
  // stats

  return result;
}
