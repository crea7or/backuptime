// Document modified at : Tuesday, May 04, 2010 3:19:58 AM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"

#include "action_7zip.h"

#include "7zip/CE7Zip.h"
#include "engine/runtime.h"
#include "items_container.h"
#include "ui/native_adapters.h"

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
  FILETIME now;
  GetSystemTimeAsFileTime(&now);
  CalculateFullBackup(&now);
  std::wstring name;
  if (!backup::engine::FormatArchiveName(info.GetString(), &name))
    return FALSE;
  m_dword64CopiedFiles = m_dword64NotCopiedFiles = m_dword64CopiedSize = 0;
  const BOOL copied = backup::engine::ArchiveFiles(
      this, NativeFolders(GetSourceFolders()), NativeFolders(GetDestinationFolders()), name, [this](CE7Zip* archive, LPCWSTR path) {
        return WriteArchive(archive, path);
      });
  const BOOL success = copied && !file_ops::Cancelled();
  if (success)
    UpdateValues(&now);
  if (!success)
    ReportFailure(L"");
  return success;
}

BOOL Action7zip::WriteArchive(CE7Zip* archive, LPCWSTR path) {
  return archive->CloseArhive(path);
}
