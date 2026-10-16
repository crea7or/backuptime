// Document modified at : Thursday, May 13, 2010 9:18:09 PM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"

#include "folder_dynamic.h"


#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

FolderDynamic::FolderDynamic() : FilesFolder(NULL) {
  type_ = TYPE_FOLDER_DYNAMIC;
}

FolderDynamic::~FolderDynamic() {
}

EntryPointer FolderDynamic::GetNewCopy() {
  FolderDynamicPointer entry = new FolderDynamic;
  *entry = *this;
  return entry;
}

LPCWSTR FolderDynamic::GetConfiguration() {
  return configuration_;
}

void FolderDynamic::SetConfiguration(LPCWSTR config) {
  configuration_ = config;
}

bool FolderDynamic::Save(picojson::object& entry_object) {
  if (!FilesFolder::Save(entry_object)) {
    return false;
  }

  if (configuration_.GetLength()) {
    entry_object["configuration"] = picojson::value(StringUtils::ToUtf8(configuration_.GetString()));
  }

  return true;
}

bool FolderDynamic::Load(picojson::object& entry_object) {
  if (!FilesFolder::Load(entry_object)) {
    return false;
  }

  configuration_ = picojson::getWstring(entry_object, "configuration", L"").c_str();

  return true;
}

LPCWSTR FolderDynamic::GetAlias() {
  CTime time;
  CString configuration;
  time = CurrentTime();
  alias_ = description_;
  CEHelper::CompleteSlash(&alias_);
  configuration = time.Format(configuration_);
  CEFile::ReplaceBadSymbols(&configuration);
  alias_ += configuration;
  return Entry::GetAlias();
}

CTime FolderDynamic::CurrentTime() const {
  return CTime::GetCurrentTime();
}
