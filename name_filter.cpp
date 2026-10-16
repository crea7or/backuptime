// Document modified at : Thursday, May 13, 2010 9:13:20 PM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"

#include "name_filter.h"

#include <shlwapi.h>

Filter::Filter() : Entry(TYPE_FILTER) {
  read_only_ = FALSE;
}

Filter::~Filter() {
}

Filter& Filter::operator=(const Filter& entry) {
  Entry::operator=(entry);
  return *this;
}

BOOL Filter::CheckExtension(LPCWSTR extension) {
  return CompareAlias(extension);
}

Filter::Filter(const Filter& entry) {
  *this = entry;
}

EntryPointer Filter::GetNewCopy() {
  FilterPointer entry = new Filter;
  *entry = *this;
  return entry;
}

bool Filter::Save(picojson::object& entry_object) {
  return Entry::Save(entry_object, FIELD_ALIAS);
}

BOOL Filter::Match(LPCWSTR filename) {
  return PathMatchSpec(filename, GetAlias());
}
