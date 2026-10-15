// Document modified at : Tuesday, September 17, 2002 08:19:55 PM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"

#include "item.h"

#include "Item_root.h"
#include "file_operations.h"
#include "item_folder.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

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
  SetSize(CEHelper::MakeDword64(lp_stFindFileData->nFileSizeLow, lp_stFindFileData->nFileSizeHigh));
}

bool Item::CaptureSnapshot(const WIN32_FIND_DATA& expected) {
  CString path;
  GetPath(&path);
  snapshot_valid_ = file_ops::ReadIdentity(path.GetString(), &snapshot_, true) && snapshot_.dwFileAttributes == expected.dwFileAttributes &&
                    ((expected.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) ||
                     (snapshot_.nFileSizeHigh == expected.nFileSizeHigh && snapshot_.nFileSizeLow == expected.nFileSizeLow &&
                      CompareFileTime(&snapshot_.ftLastWriteTime, &expected.ftLastWriteTime) == 0));
  return snapshot_valid_;
}

void Item::GetPath(LPSTRING lp_csString) {
  if (GetParentFolder() != NULL) {
    GetParentFolder()->GetPath(lp_csString);
  }
  CEHelper::CompleteSlash(lp_csString);
  *lp_csString += GetName();
}

void Item::GetPathByRoot(LPSTRING lp_csString, ItemRoot* itemRootPtr) {
  if (GetParentFolder() != NULL) {
    GetParentFolder()->GetPathByRoot(lp_csString, itemRootPtr);
    CEHelper::CompleteSlash(lp_csString);
    *lp_csString += GetName();
  } else {
    CEHelper::CompleteSlash(lp_csString);
    *lp_csString += itemRootPtr->GetName();
  }
}

void Item::GetRelativePath(LPSTRING lp_csString) {
  if (GetParentFolder() != NULL) {
    GetParentFolder()->GetRelativePath(lp_csString);
    CEHelper::CompleteSlash(lp_csString);
    *lp_csString += GetName();
  }
}

BOOL Item::IsAccessible() {
  BOOL result = FALSE;

  CString l_csItemName;
  GetPath(&l_csItemName);

  m_dwordAttributes = GetFileAttributes(l_csItemName);

  if (m_dwordAttributes != INVALID_FILE_ATTRIBUTES) {
    result = TRUE;
  }

  return result;
}
