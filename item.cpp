// Document modified at : Tuesday, September 17, 2002 08:19:55 PM , by user : Pavel Sokolov , from computer : CREA7OR
#include "engine/stdafx.h"

#include "item.h"

#include "Item_root.h"
#include "engine/native_helpers.h"
#include "file_operations.h"
#include "item_folder.h"

Item::Item(ItemFolder* lp_ceParentItemFolder) {
  m_dwordAttributes = 0;
  SetParentFolder(lp_ceParentItemFolder);
  m_enType = TYPE_ITEM_NULL;
}

Item::~Item() {
}

void Item::SetFindData(WIN32_FIND_DATA* lp_stFindFileData) {
  SetName(lp_stFindFileData->cFileName);
  SetAttributes(lp_stFindFileData->dwFileAttributes);
  SetLastWriteTime(lp_stFindFileData->ftLastWriteTime);
  SetSize((uint64_t(lp_stFindFileData->nFileSizeHigh) << 32) | lp_stFindFileData->nFileSizeLow);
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

void Item::GetPath(std::wstring* lp_csString) {
  if (GetParentFolder() != NULL) {
    GetParentFolder()->GetPath(lp_csString);
  }
  backup::engine::CompleteSlash(lp_csString);
  *lp_csString += GetName();
}

void Item::GetPathByRoot(std::wstring* lp_csString, ItemRoot* itemRootPtr) {
  if (GetParentFolder() != NULL) {
    GetParentFolder()->GetPathByRoot(lp_csString, itemRootPtr);
    backup::engine::CompleteSlash(lp_csString);
    *lp_csString += GetName();
  } else {
    backup::engine::CompleteSlash(lp_csString);
    *lp_csString += itemRootPtr->GetName();
  }
}

void Item::GetRelativePath(std::wstring* lp_csString) {
  if (GetParentFolder() != NULL) {
    GetParentFolder()->GetRelativePath(lp_csString);
    backup::engine::CompleteSlash(lp_csString);
    *lp_csString += GetName();
  }
}

BOOL Item::IsAccessible() {
  BOOL result = FALSE;

  std::wstring l_csItemName;
  GetPath(&l_csItemName);

  m_dwordAttributes = GetFileAttributes(l_csItemName.c_str());

  if (m_dwordAttributes != INVALID_FILE_ATTRIBUTES) {
    result = TRUE;
  }

  return result;
}
