// Document modified at : Thursday, May 13, 2010 9:13:02 PM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"

#include "files_folder.h"

#include "filter_dialog.h"
#include "folder_dialog.h"
#include "items_container.h"

FilesFolder::FilesFolder(LPCWSTR lp_strName) : Entry(TYPE_FOLDER) {
  m_dword64Size = 0;
  m_dword64Folders = 0;
  m_dword64Files = 0;
  SetContent(FALSE);
  SetSubFolders(TRUE);
  if (lp_strName != NULL) {
    SetAlias(lp_strName);
    Calculate();
  }
}

FilesFolder::~FilesFolder() {
}

void FilesFolder::SetSubFolders(const BOOL l_boolSubFolders) {
  m_boolSubFolders = l_boolSubFolders;
}

BOOL FilesFolder::GetSubFolders() {
  return m_boolSubFolders;
}

void FilesFolder::SetContent(BOOL l_boolContent) {
  m_boolContentOnly = l_boolContent;
}

BOOL FilesFolder::GetContent() {
  return m_boolContentOnly;
}

int FilesFolder::GetImage() {
  return ICON_FOLDER;
}

LPFILTERSCONTAINER FilesFolder::GetFilters() {
  return &m_ceFilters;
}

LPENTRY FilesFolder::GetNewCopy() {
  LPFOLDER entryPtr = new FilesFolder;
  *entryPtr = *this;
  return entryPtr;
}

bool FilesFolder::Save(picojson::object& entryObject) {
  if (!Entry::Save(entryObject, (ENTRY_FIELDS)(FIELD_ALIAS | FIELD_DESCRIPTION))) {
    return false;
  }

  entryObject["content_only"] = picojson::value(m_boolContentOnly ? true : false);
  entryObject["sub_folders"] = picojson::value(m_boolSubFolders ? true : false);

  if (!m_ceFilters.Save(entryObject, "filters")) {
    return false;
  }

  return true;
}

bool FilesFolder::Load(picojson::object& entryObject) {
  if (!Entry::Load(entryObject)) {
    return false;
  }

  m_boolContentOnly = (BOOL)picojson::getBool(entryObject, "content_only", false);
  m_boolSubFolders = (BOOL)picojson::getBool(entryObject, "sub_folders", false);

  if (!m_ceFilters.Load(entryObject, "filters")) {
    return false;
  }

  return true;
}

void FilesFolder::Calculate() {
  if (Core()->GetSystemSet()->checkFoldersSize) {
    CWaitCursor l_mfcCursor;
    ItemsContainer l_ceItemsContainer;
    l_ceItemsContainer.AddFolder(this);
    m_dword64Size = l_ceItemsContainer.GetFilesSize();
    m_dword64Folders = l_ceItemsContainer.GetTypesCount(TYPE_ITEM_FOLDER);
    m_dword64Files = l_ceItemsContainer.GetTypesCount(TYPE_ITEM_FILE);
    CEHelper::MakeBytesSizeString(&info, m_dword64Size);
  }
}

BOOL FilesFolder::Edit(DWORD l_dwordValue) {
  BOOL result = FALSE;
  if (l_dwordValue == 0) {
    FolderDialog l_ceDlg(this);
    if (l_ceDlg.DoModal() == IDOK) {
      result = TRUE;
    }
  } else if (l_dwordValue == 1) {
    CString l_csFolder;
    if (CEFile::PickTheFolder(AfxGetMainWnd(), &l_csFolder)) {
      SetAlias(l_csFolder);
      result = TRUE;
    }
  }
  Calculate();
  /*	CEFolderDlg l_mfcDlg( this );
    if ( l_mfcDlg.DoModal() == IDOK )
    {
      result = TRUE;
    }*/
  return result;
}

BOOL FilesFolder::GetListDispInfo(LVITEM* listItemPtr) {
  BOOL result = TRUE;
  if (listItemPtr->mask & LVIF_TEXT) {
    switch (listItemPtr->iSubItem) {
      case 0:  // Title
        listItemPtr->pszText = LPWSTR(GetAlias());
        break;
      case 1:  // Filters
        listItemPtr->pszText = LPWSTR(m_ceFilters.GetEntrysNamesList());
        break;
      case 2:  // Size
        listItemPtr->pszText = LPWSTR(LPCWSTR(info));
        break;
    }
  }
  if (listItemPtr->mask & LVIF_IMAGE) {
    listItemPtr->iImage = GetImage();
  }
  return result;
}
