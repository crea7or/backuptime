// Document modified at : Thursday, November 07, 2013 9:48:44 PM , by user : Pavel Sokolov , from computer: XPDEVELOPMENT
// CEItemFile.cpp: implementation of the CEItemFile class.
#include "stdafx.h"
#include "logging.h"
#include "item_file.h"
#include "item_root.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

ItemFile::ItemFile(ItemFolder* lp_ceParentItemFolder) : Item(lp_ceParentItemFolder)
{
  m_enType = TYPE_ITEM_FILE;
}

ItemFile::~ItemFile() {}

namespace
{
// CopyFileEx does not create folders; files of subfolders need their target folder chain
BOOL CreateParentFolder(const CString& filePath)
{
  CString folder = filePath.Left(filePath.ReverseFind(L'\\'));
  int error = SHCreateDirectoryEx(NULL, folder, NULL);
  if (error == ERROR_SUCCESS || error == ERROR_ALREADY_EXISTS)
  {
    return TRUE;
  }
  SetLastError(DWORD(error));
  CEFileError l_ceError(folder);
  return FALSE;
}
}

BOOL ItemFile::ActionCopy(ItemRoot* itemRootPtr, LPACTIONCOPY lp_ceAction)
{
  BOOL result = TRUE;
  CString l_csFromFile, l_csToFile, l_csError, l_csTemp, l_csMessage;
  GetPath(&l_csFromFile);
  GetPathByRoot(&l_csToFile, itemRootPtr);
  WIN32_FIND_DATA l_stToFile;
  memset(&l_stToFile, 0, sizeof(WIN32_FIND_DATA));
  WIN32_FIND_DATA l_stFromFile;
  memset(&l_stFromFile, 0, sizeof(WIN32_FIND_DATA));
  DWORD l_dwordToAttrBackUp = 0;
  DWORD l_dwordFromAttrBackUp = 0;

  BOOL l_boolTransferAttributes = FALSE;
  BOOL copy_file = TRUE;
  BOOL fixTargetAttributes = FALSE;

  // only new or modified? The last backup time belongs to the action, not to a destination:
  // an older file is skipped only when the target has it, so a new destination or a file
  // added with an old modification time (moved, unpacked, checked out) is still copied
  if (lp_ceAction->GetOptionOnlyNewAndModified() && !lp_ceAction->DoFullBackup())
  {
    if (CompareFileTime(&m_ftLastWriteTime, lp_ceAction->GetTimeOfLastBackUpPtr()) < 0 && CEFile::GetStatus(l_csToFile, &l_stToFile))
    {
      Logging::Detail(L"Not changed since the last backup: %s", l_csFromFile.GetString());
      copy_file = FALSE;
    }
  }

  // copy a file
  if (copy_file)
  {
    if (CEFile::GetStatus(l_csFromFile, &l_stFromFile))
    {
      l_dwordFromAttrBackUp = l_stFromFile.dwFileAttributes;

      // check target
      if (CEFile::GetStatus(l_csToFile, &l_stToFile))
      {
        l_dwordToAttrBackUp = l_stToFile.dwFileAttributes;

        // target file is found
        DWORD resolution = 1;
        if (l_dwordToAttrBackUp & (FILE_ATTRIBUTE_OFFLINE | FILE_ATTRIBUTE_RECALL_ON_DATA_ACCESS))
        {
          // Off-line files in OneDrive have resolutions 1 sec.
          resolution = 10000000;
        }
        if (CEFile::IsSameFileTime(&m_ftLastWriteTime, &l_stToFile.ftLastWriteTime, resolution) == FALSE)
        {
          // we have newer file! backup it but check the read only flag first
          if ((l_stToFile.dwFileAttributes & (FILE_ATTRIBUTE_READONLY | FILE_ATTRIBUTE_HIDDEN | FILE_ATTRIBUTE_SYSTEM)) > 0)
          {
            fixTargetAttributes = TRUE;
          }
          // 128 809 273 928 753 750 normal ntfs
          // 128 809 273 920 000 000 onedrive offline
          // 128 809 274 038 597 500
          // 128 809 274 030 000 000
          // 129 596 627 900 000 000 --
        }
        else
        {
          Logging::Detail(L"Unchanged, not copied: %s", l_csFromFile.GetString());
          copy_file = FALSE;
        }
      }
    }
    else
    {
      // the source disappeared or cannot be read: not copied, so not a success
      Logging::Error(L"Cannot read %s. %s", l_csFromFile.GetString(), Logging::LastWindowsError().GetString());
      lp_ceAction->CountFileNotCopied();
      result = FALSE;
      copy_file = FALSE;
    }
  }

  if (copy_file)
  {
    //
    // System file copying
    //
    if (fixTargetAttributes)
    {
      // readonly, hidden or system flag found, remove it, CopyFileEx refuses to overwrite such a file
      l_stToFile.dwFileAttributes &= ~(FILE_ATTRIBUTE_READONLY | FILE_ATTRIBUTE_HIDDEN | FILE_ATTRIBUTE_SYSTEM);
      if (CEFile::SetFileAttributes(l_csToFile, l_stToFile.dwFileAttributes) == FALSE)
      {
        copy_file = FALSE;
        result = FALSE;
        CEFileError l_ceError(l_csToFile.GetString());
      }
    }

    if (copy_file)
    {
      // check if directory is exist, error reported in CreateLocaly
      if (itemRootPtr->CreateLocaly(NULL) && CreateParentFolder(l_csToFile))
      {
        // Now safe to copy
        if (l_dwordFromAttrBackUp & (FILE_ATTRIBUTE_REPARSE_POINT | FILE_ATTRIBUTE_SPARSE_FILE))
        {
          result = CopyFileEx(l_csFromFile,
            l_csToFile,
            NULL,
            NULL,
            NULL,
            COPY_FILE_ALLOW_DECRYPTED_DESTINATION | 0x00000800);  // 0x00000800 = COPY_FILE_COPY_SYMLINK
          l_boolTransferAttributes = TRUE;
        }
        else if ((l_dwordFromAttrBackUp | l_dwordToAttrBackUp) & (FILE_ATTRIBUTE_OFFLINE | FILE_ATTRIBUTE_RECALL_ON_DATA_ACCESS))
        {
          // cloud placeholders (OneDrive) are copied by the shell
          result = CEFile::ShellCopy(l_csFromFile, l_csToFile);
        }
        else
        {
          // SHFileOperation is much slower per file, regular files go through CopyFileEx
          result = CEFile::ApiCopy(l_csFromFile, l_csToFile);
        }

        // the reason is read before cleanup calls can replace it
        const DWORD copyError = result ? 0 : GetLastError();
        if (result)
        {
          // Stats
          lp_ceAction->CountFileCopied();

          DWORD64 dword64SizeFile = l_stFromFile.nFileSizeLow;
          dword64SizeFile |= (DWORD64(l_stFromFile.nFileSizeHigh) << 32);
          lp_ceAction->AddCopiedSize(dword64SizeFile);

          // Stats
          if (l_boolTransferAttributes == TRUE)
          {
            result = CEFile::CopyFileAttributes(l_csFromFile, l_csToFile);
          }
        }
        else
        {
          // Stats
          lp_ceAction->CountFileNotCopied();
          // Stats

          // Restore original attributes if changed
          if (fixTargetAttributes)
          {
            CEFile::SetFileAttributes(l_csToFile.GetString(), l_dwordToAttrBackUp);
          }
          Logging::Error(L"Cannot copy %s to %s. %s", l_csFromFile.GetString(), l_csToFile.GetString(), Logging::WindowsError(copyError).GetString());
          copy_file = FALSE;  // reported here with its reason
        }
      }
      else
      {
        // the folder creation reported its error; the file was not copied
        lp_ceAction->CountFileNotCopied();
        result = FALSE;
        copy_file = FALSE;
      }
    }
  }

  // copy a file
  if (copy_file)
  {
    if (result)
    {
      if (Core()->GetSystemSet()->includeCopiedFilesInLog)
      {
        Core()->GetLanguage()->GetString(0x00, 0x2D, &l_csTemp);
        l_csMessage.Format(l_csTemp.GetString(), l_csToFile.GetString());
        Core()->GetMessages()->AddMessage(l_csMessage, MICON_INFO);
      }
    }
    else
    {
      //
      Core()->GetLanguage()->GetString(0x00, 0x18, &l_csTemp);
      l_csError.Format(l_csTemp.GetString(), l_csFromFile.GetString(), l_csToFile.GetString());
      Core()->GetMessages()->AddMessage(l_csError, MICON_ERROR);
    }
  }
  return result;
}

BOOL ItemFile::ActionZip(const LP7ZIP lp_ce7ZipFile, LPACTION7ZIP lp_ceAction)
{
  BOOL result = TRUE, l_boolZipFile = TRUE;
  CString l_csFullFileName, l_csShortFileName, l_csError, l_csTemp;
  GetPath(&l_csFullFileName);
  GetRelativePath(&l_csShortFileName);

  // only new or modified?
  if (lp_ceAction->GetOptionOnlyNewAndModified())
  {
    if (CompareFileTime(&m_ftLastWriteTime, lp_ceAction->GetTimeOfLastBackUpPtr()) < 0)
    {
      // file is not so new
      // maybe a full backup?
      l_boolZipFile = lp_ceAction->DoFullBackup();
    }
  }

  if (l_boolZipFile)
  {
    result = lp_ce7ZipFile->AddFileToArchive(l_csShortFileName, l_csFullFileName);

    if (result)
    {
      // Stats
      lp_ceAction->CountFileCopied();
      DWORD64 l_dword64SizeFile = 0;
      if (CEFile::GetLength(l_csFullFileName, &l_dword64SizeFile))
      {
        lp_ceAction->AddCopiedSize(l_dword64SizeFile);
      }
      // Stats

      if (Core()->GetSystemSet()->includeCopiedFilesInLog)
      {
        Core()->GetLanguage()->GetString(0x00, 0x2E, &l_csTemp);
        l_csError.Format(l_csTemp.GetString(), l_csFullFileName.GetString(), lp_ce7ZipFile->GetArchiveName());
        Core()->GetMessages()->AddMessage(l_csError, MICON_INFO);
      }
    }
    else
    {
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

BOOL ItemFile::RemoveLocaly(BOOL l_boolRemoveReadOnly, LPACTIONDELETE lp_ceActionDelete)
{
  BOOL result;
  CString l_csFullFileName;
  GetPath(&l_csFullFileName);
  DWORD l_dwordAttr;
  if (l_boolRemoveReadOnly)
  {
    l_dwordAttr = CEFile::GetFileAttributes(l_csFullFileName);
    if ((l_dwordAttr & FILE_ATTRIBUTE_READONLY) > 0)
    {
      l_dwordAttr ^= FILE_ATTRIBUTE_READONLY;
      CEFile::SetFileAttributes(l_csFullFileName, l_dwordAttr);
    }
  }

  DWORD64 l_dword64Size = 0;
  CEFile::GetLength(l_csFullFileName, &l_dword64Size);
  result = CEFile::Remove(l_csFullFileName);

  // stats
  if (result)
  {
    lp_ceActionDelete->CountFileCopied();
    lp_ceActionDelete->AddCopiedSize(l_dword64Size);
  }
  else
  {
    lp_ceActionDelete->CountFileNotCopied();
  }
  // stats

  return result;
}
