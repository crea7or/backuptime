// Document modified at : Tuesday, September 17, 2002 08:19:55 PM , by user : Pavel Sokolov , from computer : CREA7OR
#include "engine/stdafx.h"

#include "item.h"

#include "Item_root.h"
#include "engine/native_helpers.h"
#include "file_operations.h"
#include "item_folder.h"

Item::Item(ItemFolder* parent_item_folder) {
  attributes_ = 0;
  SetParentFolder(parent_item_folder);
  type_ = TYPE_ITEM_NULL;
}

Item::~Item() {
}

void Item::SetFindData(WIN32_FIND_DATA* find_file_data) {
  SetName(find_file_data->cFileName);
  SetAttributes(find_file_data->dwFileAttributes);
  SetLastWriteTime(find_file_data->ftLastWriteTime);
  SetSize((uint64_t(find_file_data->nFileSizeHigh) << 32) | find_file_data->nFileSizeLow);
}

bool Item::CaptureSnapshot(const WIN32_FIND_DATA& expected) {
  std::wstring path;
  GetPath(&path);
  snapshot_valid_ = file_ops::ReadIdentity(path.c_str(), &snapshot_, true) && snapshot_.dwFileAttributes == expected.dwFileAttributes &&
                    ((expected.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) ||
                     (snapshot_.nFileSizeHigh == expected.nFileSizeHigh && snapshot_.nFileSizeLow == expected.nFileSizeLow &&
                      CompareFileTime(&snapshot_.ftLastWriteTime, &expected.ftLastWriteTime) == 0));
  return snapshot_valid_;
}

void Item::GetPath(std::wstring* text_output) {
  if (GetParentFolder() != NULL) {
    GetParentFolder()->GetPath(text_output);
  }
  backup::engine::CompleteSlash(text_output);
  *text_output += GetName();
}

void Item::GetPathByRoot(std::wstring* text_output, ItemRoot* item_root) {
  if (GetParentFolder() != NULL) {
    GetParentFolder()->GetPathByRoot(text_output, item_root);
    backup::engine::CompleteSlash(text_output);
    *text_output += GetName();
  } else {
    backup::engine::CompleteSlash(text_output);
    *text_output += item_root->GetName();
  }
}

void Item::GetRelativePath(std::wstring* text_output) {
  if (GetParentFolder() != NULL) {
    GetParentFolder()->GetRelativePath(text_output);
    backup::engine::CompleteSlash(text_output);
    *text_output += GetName();
  }
}

BOOL Item::IsAccessible() {
  BOOL result = FALSE;

  std::wstring item_name;
  GetPath(&item_name);

  attributes_ = GetFileAttributes(item_name.c_str());

  if (attributes_ != INVALID_FILE_ATTRIBUTES) {
    result = TRUE;
  }

  return result;
}
