// Document modified at : Tuesday, May 04, 2010 3:19:58 AM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"

#include "action_7zip.h"

#include "7zip/CE7Zip.h"
#include "action_7zip_dialog.h"
#include "items_container.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

Action7zip::Action7zip() : Action(TYPE_ACTION_7ZIP) {
  m_dword64CopiedFiles = 0;
  m_dword64NotCopiedFiles = 0;
  m_dword64CopiedSize = 0;
}

Action7zip::~Action7zip() {
}

Action7zip::Action7zip(const Action7zip& actionObject)  // copy
{
  *this = actionObject;
}

Action7zip& Action7zip::operator=(const Action7zip& actionObject) {
  Entry::operator=(actionObject);
  AdvancedFilter::operator=(actionObject);
  m_dword64CopiedFiles = 0;
  m_dword64NotCopiedFiles = 0;
  m_dword64CopiedSize = 0;

  m_ceSourceFolders = actionObject.m_ceSourceFolders;
  m_ceDestinationFolders = actionObject.m_ceDestinationFolders;

  return *this;
}

bool Action7zip::Save(picojson::object& entryObject) {
  if (!Action::Save(entryObject)) {
    return false;
  }
  if (!AdvancedFilter::Save(entryObject)) {
    return false;
  }

  if (!m_ceSourceFolders.Save(entryObject, "source_folders")) {
    return false;
  }
  if (!m_ceDestinationFolders.Save(entryObject, "destination_folders")) {
    return false;
  }

  return true;
}

bool Action7zip::Load(picojson::object& entryObject) {
  if (!Action::Load(entryObject)) {
    return false;
  }
  if (!AdvancedFilter::Load(entryObject)) {
    return false;
  }

  if (!m_ceSourceFolders.Load(entryObject, "source_folders")) {
    return false;
  }
  if (!m_ceDestinationFolders.Load(entryObject, "destination_folders")) {
    return false;
  }

  return true;
}

LPENTRY Action7zip::GetNewCopy() {
  LPACTION7ZIP entryPtr = new Action7zip;
  *entryPtr = *this;
  return entryPtr;
}

BOOL Action7zip::StartAction(const Job* job) {
  file_ops::Operation operation(job);
  if (!operation)
    return FALSE;
  BOOL result = TRUE;

  // time of the last backup
  FILETIME l_stCurrentFileTime;
  GetSystemTimeAsFileTime(&l_stCurrentFileTime);
  // time of the last backup

  // precalculate time of next backup
  CalculateFullBackup(&l_stCurrentFileTime);
  // precalculate time of next backup

  ItemsContainer sourceItems;
  ItemsContainer destinationItems;
  if (!sourceItems.AddFoldersContainer(GetSourceFolders(), TRUE) || !destinationItems.AddFoldersContainer(GetDestinationFolders(), FALSE)) {
    Core()->GetMessages()->AddMessage(L"Archive source or destination could not be resolved or enumerated safely.", MICON_ERROR);
    return FALSE;
  }
  if (!sourceItems.ValidateDestinations(&destinationItems)) {
    CString message;
    Core()->GetLanguage()->GetString(0x00, 0x36, &message);
    Core()->GetMessages()->AddMessage(message, MICON_ERROR);
    return FALSE;
  }
  CString l_csName;
  CTime l_mfcTime;
  l_mfcTime = CTime::GetCurrentTime();
  l_csName = l_mfcTime.Format(info);
  CEFile::ReplaceBadSymbols(&l_csName);
  if (l_csName.IsEmpty()) {
    l_csName = _T( "Untitled" );
  }
  l_csName += _T( ".7z" );

  LPITEMROOT itemRootPtr;
  int dstCount = destinationItems.GetSize();
  int l_intSrcCount = sourceItems.GetSize();

  CString archivePath, l_csTemp, l_csError;
  for (int l_intInd = 0; l_intInd < dstCount; l_intInd++) {
    CE7Zip archive7Zip;
    itemRootPtr = destinationItems.GetAt(l_intInd);
    if (itemRootPtr->CreateLocaly(itemRootPtr->GetName())) {
      if (itemRootPtr->IsAccessible()) {
        m_dword64CopiedFiles = 0;
        m_dword64NotCopiedFiles = 0;
        m_dword64CopiedSize = 0;

        archivePath.Empty();
        itemRootPtr->GetPath(&archivePath);
        CEHelper::CompleteSlash(&archivePath);
        archivePath += l_csName;
        archive7Zip.SetArchiveName(archivePath);
        archive7Zip.SetDestinationGuard(itemRootPtr);

        BOOL sources_ok = TRUE;
        for (int cnt = 0; cnt < l_intSrcCount; cnt++) {
          if (!sourceItems.GetAt(cnt)->ActionZip(&archive7Zip, this)) {
            result = FALSE;
            sources_ok = FALSE;
          }
        }
        if (!sources_ok) {
          continue;
        }

        if (WriteArchive(&archive7Zip, archivePath) == FALSE) {
          Core()->GetLanguage()->GetString(0x00, 0x17, &l_csTemp);
          l_csError.Format(l_csTemp.GetString(), archivePath.GetString());
          Core()->GetMessages()->AddMessage(l_csError, MICON_ERROR);
          result = FALSE;
          break;
        } else {
          CString l_csMessage, l_csSizeFiles, l_csSizeArchive;
          Core()->GetLanguage()->GetString(0, 0x32, &l_csTemp);
          CEHelper::MakeBytesSizeString(&l_csSizeFiles, m_dword64CopiedSize);

          DWORD64 l_dword64SizeFile = 0;
          if (!CEFile::GetLength(archivePath, &l_dword64SizeFile)) {
            result = FALSE;
            Core()->GetMessages()->AddMessage(L"Archive output could not be read: " + archivePath, MICON_ERROR);
            continue;
          }
          CEHelper::MakeBytesSizeString(&l_csSizeArchive, l_dword64SizeFile);

          l_csMessage.Format(l_csTemp.GetString(), archivePath.GetString(), m_dword64CopiedFiles, m_dword64NotCopiedFiles);
          l_csMessage += _T( " " ) + l_csSizeFiles;

          Core()->GetLanguage()->GetString(0, 0x33, &l_csTemp);
          l_csSizeFiles.Format(l_csTemp.GetString(), l_csSizeArchive.GetString());
          l_csMessage += l_csSizeFiles;

          Core()->GetMessages()->AddMessage(l_csMessage, MICON_INFO);
        }
      } else {
        result = FALSE;
        CString l_csMessage;
        Core()->GetLanguage()->GetString(0, 0x30, &l_csTemp);
        itemRootPtr->GetPath(&l_csName);
        l_csMessage.Format(l_csTemp.GetString(), l_csName.GetString());
        Core()->GetMessages()->AddMessage(l_csMessage, MICON_ERROR);
      }
    } else {
      result = FALSE;
    }
  }

  result = result && !file_ops::Cancelled();
  if (result) {
    UpdateValues(&l_stCurrentFileTime);
  }
  return result;
}

BOOL Action7zip::Edit(DWORD) {
  const ProgressBinding progress = CaptureProgress();
  Action7zip draft(*this);
  if (RunArchiveEditor(&draft) != IDOK)
    return FALSE;
  *this = draft;
  RestoreProgress(progress);
  return TRUE;
}

INT_PTR Action7zip::RunArchiveEditor(Action7zip* draft) {
  Action7zipDialog dialog(draft);
  return dialog.DoModal();
}

BOOL Action7zip::WriteArchive(CE7Zip* archive, LPCWSTR path) {
  return archive->CloseArhive(path);
}
