// Document modified at : Thursday, May 13, 2010 9:13:02 PM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"

#include "files_folder.h"

#include "items_container.h"

FilesFolder::FilesFolder(LPCWSTR name) : Entry(TYPE_FOLDER) {
  size_ = 0;
  folders_ = 0;
  files_ = 0;
  SetContent(FALSE);
  SetSubFolders(TRUE);
  if (name != NULL) {
    SetAlias(name);
    Calculate();
  }
}

FilesFolder::~FilesFolder() {
}

void FilesFolder::SetSubFolders(const BOOL sub_folders) {
  sub_folders_ = sub_folders;
}

BOOL FilesFolder::GetSubFolders() {
  return sub_folders_;
}

void FilesFolder::SetContent(BOOL content) {
  content_only_ = content;
}

BOOL FilesFolder::GetContent() {
  return content_only_;
}

FiltersContainerPointer FilesFolder::GetFilters() {
  return &filters_;
}

EntryPointer FilesFolder::GetNewCopy() {
  FilesFolderPointer entry = new FilesFolder;
  *entry = *this;
  return entry;
}

bool FilesFolder::Save(picojson::object& entry_object) {
  if (!Entry::Save(entry_object, (EntryFields)(FIELD_ALIAS | FIELD_DESCRIPTION))) {
    return false;
  }

  entry_object["content_only"] = picojson::value(content_only_ ? true : false);
  entry_object["sub_folders"] = picojson::value(sub_folders_ ? true : false);

  if (!filters_.Save(entry_object, "filters")) {
    return false;
  }

  return true;
}

bool FilesFolder::Load(picojson::object& entry_object) {
  if (!Entry::Load(entry_object)) {
    return false;
  }

  content_only_ = (BOOL)picojson::getBool(entry_object, "content_only", false);
  sub_folders_ = (BOOL)picojson::getBool(entry_object, "sub_folders", false);

  if (!filters_.Load(entry_object, "filters")) {
    return false;
  }

  return true;
}

void FilesFolder::Calculate() {
  if (Core()->GetSystemSet()->check_folders_size_) {
    CWaitCursor cursor;
    ItemsContainer items_container;
    items_container.AddFolder(this);
    size_ = items_container.GetFilesSize();
    folders_ = items_container.GetTypesCount(TYPE_ITEM_FOLDER);
    files_ = items_container.GetTypesCount(TYPE_ITEM_FILE);
    CEHelper::MakeBytesSizeString(&info_, size_);
  }
}
