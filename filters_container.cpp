// Document modified at : Sunday, October 16, 2016 2:16:37 AM , by user : Pavel , from computer : CREA7OR
#include "stdafx.h"

#include "filters_container.h"

FiltersContainer::FiltersContainer() {
  m_intMode = 0;
  m_stFlags.SetFlags(0);
}

FiltersContainer::~FiltersContainer() {
}

FiltersContainer& FiltersContainer::operator=(const FiltersContainer& l_ceContainer) {
  AbstractContainer::operator=(l_ceContainer);
  m_intMode = l_ceContainer.m_intMode;
  m_stFlags = l_ceContainer.m_stFlags;
  return *this;
}

FiltersContainer::FiltersContainer(const FiltersContainer& l_ceContainer) {
  *this = l_ceContainer;
}

LPENTRY FiltersContainer::GetNew(const TYPE_ENTRY entryType) {
  LPENTRY entryPtr = NULL;
  switch (entryType) {
    case TYPE_FILTER:
      entryPtr = new Filter;
      break;
  }
  return entryPtr;
}

BOOL FiltersContainer::CheckThePath(LPCWSTR lp_strPath) {
  if (MatchBy(lp_strPath) == FALSE) {
    return !GetModeBool();
  } else {
    return GetModeBool();
  }
}

BOOL FiltersContainer::MatchBy(LPCWSTR lp_strAlias) {
  BOOL result = FALSE;
  LPFILTER lp_ceFilter = dynamic_cast<LPFILTER>(GetFirstEntry());
  while (lp_ceFilter != NULL) {
    if (lp_ceFilter->Match(lp_strAlias)) {
      result = TRUE;
      break;
    }
    lp_ceFilter = dynamic_cast<LPFILTER>(GetNextEntry());
  };
  return result;
}

BOOL FiltersContainer::CheckThePath(WIN32_FIND_DATA* lp_stFindData) {
  if (MatchBy(lp_stFindData) == FALSE) {
    return !GetModeBool();
  } else {
    return GetModeBool();
  }
}

BOOL FiltersContainer::MatchBy(WIN32_FIND_DATA* lp_stFindData) {
  BOOL result = FALSE;

  if ((GetFlags()->GetFlag(enFILTERS_HIDDEN) == TRUE) && ((lp_stFindData->dwFileAttributes & FILE_ATTRIBUTE_HIDDEN) > 0)) {
    result = TRUE;
  } else if ((GetFlags()->GetFlag(enFILTERS_SYSTEM) == TRUE) && ((lp_stFindData->dwFileAttributes & FILE_ATTRIBUTE_SYSTEM) > 0)) {
    result = TRUE;
  } else if ((GetFlags()->GetFlag(enFILTERS_SYMLINK) == TRUE) && ((lp_stFindData->dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) > 0)) {
    result = TRUE;
  } else {
    result = MatchBy(lp_stFindData->cFileName);
  }

  return result;
}

BOOL FiltersContainer::GetModeBool() {
  // 1 - Include
  // 0 - Exclude
  BOOL result = FALSE;
  if (m_intMode == 1) {
    result = TRUE;
  }
  return result;
}

bool FiltersContainer::Save(picojson::object& entryObject, const LPSTR name) {
  if (!AbstractContainer::Save(entryObject, name)) {
    return false;
  }

  DWORD l_dwordFlags = GetFlags()->GetFlags();
  entryObject["filters_exclude_mode"] = picojson::value((bool)(m_intMode == 0));
  entryObject["filters_flags"] = picojson::value((int64_t)l_dwordFlags);

  return true;
}

bool FiltersContainer::Load(picojson::object& entryObject, const LPSTR name) {
  if (!AbstractContainer::Load(entryObject, name)) {
    return false;
  }

  m_intMode = picojson::getBool(entryObject, "filters_exclude_mode", true) ? 0 : 1;
  GetFlags()->SetFlags((DWORD)picojson::getInt64(entryObject, "filters_flags", 0));

  return true;
}
