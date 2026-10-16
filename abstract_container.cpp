// Document modified at : Saturday, March 20, 2010 5:22:55 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CEAbstractContainer.cpp: implementation of the CEAbstractContainer class.
#include "stdafx.h"

#include "abstract_container.h"

#include "domain/model.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

AbstractContainer::AbstractContainer() {
  m_boolUserAccess = TRUE;
  m_boolTwoColumns = FALSE;
}

AbstractContainer::~AbstractContainer() {
}

AbstractContainer::AbstractContainer(const AbstractContainer& l_ceAbstractContainer) {
  *this = l_ceAbstractContainer;
}

AbstractContainer& AbstractContainer::operator=(const AbstractContainer& other) {
  if (this == &other) {
    return *this;
  }
  std::vector<std::unique_ptr<Entry>> copies;
  copies.reserve(other.entries.size());
  for (const auto& entry : other.entries) {
    copies.push_back(std::unique_ptr<Entry>(entry->GetNewCopy()));
  }
  entries.swap(copies);
  entry_iterator_ = 0;
  m_boolUserAccess = other.m_boolUserAccess;
  m_boolTwoColumns = other.m_boolTwoColumns;
  return *this;
}

BOOL AbstractContainer::DeleteEntry(const LPENTRY entryPtr) {
  BOOL l_boolReturn = FALSE;
  int cnt = SearchBy(entryPtr);
  CString l_csLogText, l_csText;
  if (cnt != -1) {
    Core()->GetLanguage()->GetString(0x00, 0x02, &l_csText);
    l_csLogText.Format(l_csText, entryPtr->GetItemName(), entryPtr->GetAlias());

    entries.erase(entries.begin() + cnt);

    Core()->GetMessages()->AddMessage(l_csLogText, MICON_INFO);
    l_boolReturn = TRUE;
  }
  return l_boolReturn;
}

int AbstractContainer::SearchBy(const LPENTRY entryPtr) {
  int l_intResult = -1;
  int l_intSize = GetEntriesCount();
  for (int cnt = 0; cnt < l_intSize; cnt++) {
    if (entries[cnt].get() == entryPtr) {
      l_intResult = cnt;
      break;
    }
  }
  return l_intResult;
}

int AbstractContainer::SearchBy(LPCWSTR lp_strAlias) {
  int l_intSize = GetEntriesCount();
  for (int cnt = 0; cnt < l_intSize; cnt++) {
    if (entries[cnt]->CompareAlias(lp_strAlias)) {
      return cnt;
    }
  }
  return -1;
}

LPENTRY AbstractContainer::GetByAlias(LPCWSTR lp_strAlias) {
  LPENTRY entryPtr;
  int l_intSize = GetEntriesCount();
  for (int cnt = 0; cnt < l_intSize; cnt++) {
    entryPtr = entries[cnt].get();
    if (entryPtr->CompareAlias(lp_strAlias)) {
      return entryPtr;
    }
  }
  return NULL;
}

bool AbstractContainer::Load(picojson::object& container_object, const LPSTR name) {
  const auto array = container_object.find(name);
  if (array == container_object.end() || !array->second.is<picojson::array>()) {
    return false;
  }
  std::vector<std::unique_ptr<Entry>> loaded;
  for (const auto& value : array->second.get<picojson::array>()) {
    if (!value.is<picojson::object>()) {
      return false;
    }
    const auto& input = value.get<picojson::object>();
    const int64_t type = picojson::getInt64(input, "type", -1);
    if (type < 0 || type > (std::numeric_limits<int>::max)() || !picojson::ValidateEntryFields(input)) {
      return false;
    }
    backup::domain::Definition definition;
    if (type != TYPE_MESSAGE && !backup::domain::Definition::Load(input, &definition)) {
      return false;
    }
    picojson::object object = type == TYPE_MESSAGE ? input : definition.Save();
    std::unique_ptr<Entry> entry(GetNew(static_cast<TYPE_ENTRY>(type)));
    if (!entry || !entry->Load(object)) {
      return false;
    }
    loaded.push_back(std::move(entry));
  }
  entries.swap(loaded);
  entry_iterator_ = 0;
  return true;
}

bool AbstractContainer::Save(picojson::object& container_object, const LPSTR name) {
  picojson::array jsonArray;
  for (const auto& entry : entries) {
    picojson::object entryObject;
    entryObject["type"] = picojson::value(static_cast<int64_t>(entry->GetType()));
    if (!entry->Save(entryObject)) {
      return false;
    }
    if (entry->GetType() != TYPE_MESSAGE) {
      backup::domain::Definition definition;
      if (!backup::domain::Definition::Load(entryObject, &definition)) {
        return false;
      }
      entryObject = definition.Save();
    }
    jsonArray.push_back(picojson::value(entryObject));
  }

  container_object[name].set<picojson::value::array>(jsonArray);

  return true;
}

BOOL AbstractContainer::IsValid(AbstractContainer* containerPtr) {
  BOOL result = FALSE;
  if (dynamic_cast<LPABSTRACTCONTAINER>(containerPtr) != NULL) {
    result = TRUE;
  }
  return result;
}
