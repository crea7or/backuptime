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
  user_access_ = TRUE;
  two_columns_ = FALSE;
}

AbstractContainer::~AbstractContainer() {
}

AbstractContainer::AbstractContainer(const AbstractContainer& abstract_container) {
  *this = abstract_container;
}

AbstractContainer& AbstractContainer::operator=(const AbstractContainer& other) {
  if (this == &other) {
    return *this;
  }
  std::vector<std::unique_ptr<Entry>> copies;
  copies.reserve(other.entries_.size());
  for (const auto& entry : other.entries_) {
    copies.push_back(std::unique_ptr<Entry>(entry->GetNewCopy()));
  }
  entries_.swap(copies);
  entry_iterator_ = 0;
  user_access_ = other.user_access_;
  two_columns_ = other.two_columns_;
  return *this;
}

BOOL AbstractContainer::DeleteEntry(const EntryPointer entry) {
  BOOL success = FALSE;
  int cnt = SearchBy(entry);
  CString log_text, text;
  if (cnt != -1) {
    Core()->GetLanguage()->GetString(LNG_MESSAGE_SUCCESSFULLY_DELETED, &text);
    log_text.Format(text, entry->GetItemName(), entry->GetAlias());

    entries_.erase(entries_.begin() + cnt);

    Core()->GetMessages()->AddMessage(log_text, MICON_INFO);
    success = TRUE;
  }
  return success;
}

int AbstractContainer::SearchBy(const EntryPointer entry) {
  int result = -1;
  int size = GetEntriesCount();
  for (int cnt = 0; cnt < size; cnt++) {
    if (entries_[cnt].get() == entry) {
      result = cnt;
      break;
    }
  }
  return result;
}

int AbstractContainer::SearchBy(LPCWSTR alias) {
  int size = GetEntriesCount();
  for (int cnt = 0; cnt < size; cnt++) {
    if (entries_[cnt]->CompareAlias(alias)) {
      return cnt;
    }
  }
  return -1;
}

EntryPointer AbstractContainer::GetByAlias(LPCWSTR alias) {
  EntryPointer entry;
  int size = GetEntriesCount();
  for (int cnt = 0; cnt < size; cnt++) {
    entry = entries_[cnt].get();
    if (entry->CompareAlias(alias)) {
      return entry;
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
    std::unique_ptr<Entry> entry(GetNew(static_cast<EntryType>(type)));
    if (!entry || !entry->Load(object)) {
      return false;
    }
    loaded.push_back(std::move(entry));
  }
  entries_.swap(loaded);
  entry_iterator_ = 0;
  return true;
}

bool AbstractContainer::Save(picojson::object& container_object, const LPSTR name) {
  picojson::array json_array;
  for (const auto& entry : entries_) {
    picojson::object entry_object;
    entry_object["type"] = picojson::value(static_cast<int64_t>(entry->GetType()));
    if (!entry->Save(entry_object)) {
      return false;
    }
    if (entry->GetType() != TYPE_MESSAGE) {
      backup::domain::Definition definition;
      if (!backup::domain::Definition::Load(entry_object, &definition)) {
        return false;
      }
      entry_object = definition.Save();
    }
    json_array.push_back(picojson::value(entry_object));
  }

  container_object[name].set<picojson::value::array>(json_array);

  return true;
}

BOOL AbstractContainer::IsValid(AbstractContainer* container) {
  BOOL result = FALSE;
  if (dynamic_cast<AbstractContainerPointer>(container) != NULL) {
    result = TRUE;
  }
  return result;
}
