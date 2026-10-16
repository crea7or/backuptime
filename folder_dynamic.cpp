// Document modified at : Thursday, May 13, 2010 9:18:09 PM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"

#include "folder_dynamic.h"

#include "folder_dialog.h"
#include "folder_dynamic_dialog.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

FolderDynamic::FolderDynamic() : FilesFolder(NULL) {
  type = TYPE_FOLDER_DYNAMIC;
}

FolderDynamic::~FolderDynamic() {
}

LPENTRY FolderDynamic::GetNewCopy() {
  LPFOLDERDYNAMIC entryPtr = new FolderDynamic;
  *entryPtr = *this;
  return entryPtr;
}

int FolderDynamic::GetImage() {
  return ICON_FOLDER_DYNAMIC;
}

LPCWSTR FolderDynamic::GetConfiguration() {
  return m_csConfiguration;
}

void FolderDynamic::SetConfiguration(LPCWSTR lp_strConfig) {
  m_csConfiguration = lp_strConfig;
}

bool FolderDynamic::Save(picojson::object& entryObject) {
  if (!FilesFolder::Save(entryObject)) {
    return false;
  }

  if (m_csConfiguration.GetLength()) {
    entryObject["configuration"] = picojson::value(StringUtils::ToUtf8(m_csConfiguration.GetString()));
  }

  return true;
}

bool FolderDynamic::Load(picojson::object& entryObject) {
  if (!FilesFolder::Load(entryObject)) {
    return false;
  }

  m_csConfiguration = picojson::getWstring(entryObject, "configuration", L"").c_str();

  return true;
}

BOOL FolderDynamic::Edit(DWORD l_dwordValue) {
  BOOL result = FALSE;
  CEDialog* dialogPtr = NULL;
  if (l_dwordValue == 0) {
    dialogPtr = new FolderDialog(this);
  } else if (l_dwordValue == 1) {
    dialogPtr = new FolderDynamicDialog(this);
  }
  if (dialogPtr != NULL) {
    if (dialogPtr->DoModal() == IDOK) {
      result = TRUE;
    }
    delete dialogPtr;
    Calculate();
  }
  return result;
}

LPCWSTR FolderDynamic::GetAlias() {
  CTime l_mfcTime;
  CString l_csConfiguration;
  l_mfcTime = CurrentTime();
  alias = description;
  CEHelper::CompleteSlash(&alias);
  l_csConfiguration = l_mfcTime.Format(m_csConfiguration);
  CEFile::ReplaceBadSymbols(&l_csConfiguration);
  alias += l_csConfiguration;
  return Entry::GetAlias();
}

CTime FolderDynamic::CurrentTime() const {
  return CTime::GetCurrentTime();
}
