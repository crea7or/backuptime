// Document modified at : Sunday, October 16, 2016 2:16:37 AM , by user : Pavel , from computer : CREA7OR
#include "stdafx.h"

#include "filters_container.h"

FiltersContainer::FiltersContainer() {
  mode_ = 0;
  flags_.SetFlags(0);
}

FiltersContainer::~FiltersContainer() {
}

FiltersContainer& FiltersContainer::operator=(const FiltersContainer& container) {
  AbstractContainer::operator=(container);
  mode_ = container.mode_;
  flags_ = container.flags_;
  return *this;
}

FiltersContainer::FiltersContainer(const FiltersContainer& container) {
  *this = container;
}

EntryPointer FiltersContainer::GetNew(const EntryType entry_type) {
  EntryPointer entry = NULL;
  switch (entry_type) {
    case TYPE_FILTER:
      entry = new Filter;
      break;
  }
  return entry;
}

BOOL FiltersContainer::CheckThePath(LPCWSTR path) {
  if (MatchBy(path) == FALSE) {
    return !GetModeBool();
  } else {
    return GetModeBool();
  }
}

BOOL FiltersContainer::MatchBy(LPCWSTR alias) {
  BOOL result = FALSE;
  FilterPointer filter = dynamic_cast<FilterPointer>(GetFirstEntry());
  while (filter != NULL) {
    if (filter->Match(alias)) {
      result = TRUE;
      break;
    }
    filter = dynamic_cast<FilterPointer>(GetNextEntry());
  };
  return result;
}

BOOL FiltersContainer::CheckThePath(WIN32_FIND_DATA* find_data) {
  if (MatchBy(find_data) == FALSE) {
    return !GetModeBool();
  } else {
    return GetModeBool();
  }
}

BOOL FiltersContainer::MatchBy(WIN32_FIND_DATA* find_data) {
  BOOL result = FALSE;

  if ((GetFlags()->GetFlag(enFILTERS_HIDDEN) == TRUE) && ((find_data->dwFileAttributes & FILE_ATTRIBUTE_HIDDEN) > 0)) {
    result = TRUE;
  } else if ((GetFlags()->GetFlag(enFILTERS_SYSTEM) == TRUE) && ((find_data->dwFileAttributes & FILE_ATTRIBUTE_SYSTEM) > 0)) {
    result = TRUE;
  } else if ((GetFlags()->GetFlag(enFILTERS_SYMLINK) == TRUE) && ((find_data->dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) > 0)) {
    result = TRUE;
  } else {
    result = MatchBy(find_data->cFileName);
  }

  return result;
}

BOOL FiltersContainer::GetModeBool() {
  // 1 - Include
  // 0 - Exclude
  BOOL result = FALSE;
  if (mode_ == 1) {
    result = TRUE;
  }
  return result;
}

bool FiltersContainer::Save(picojson::object& entry_object, const LPSTR name) {
  if (!AbstractContainer::Save(entry_object, name)) {
    return false;
  }

  DWORD flags = GetFlags()->GetFlags();
  entry_object["filters_exclude_mode"] = picojson::value((bool)(mode_ == 0));
  entry_object["filters_flags"] = picojson::value((int64_t)flags);

  return true;
}

bool FiltersContainer::Load(picojson::object& entry_object, const LPSTR name) {
  if (!AbstractContainer::Load(entry_object, name)) {
    return false;
  }

  mode_ = picojson::getBool(entry_object, "filters_exclude_mode", true) ? 0 : 1;
  GetFlags()->SetFlags((DWORD)picojson::getInt64(entry_object, "filters_flags", 0));

  return true;
}
