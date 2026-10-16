// Document modified at : Thursday, May 13, 2010 9:14:11 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CEEntry.cpp: implementation of the CEEntry class.
#include "stdafx.h"

#include "entry.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

Entry::Entry(EntryType entry_type) {
  read_only_ = FALSE;
  active_ = FALSE;
  type_ = entry_type;
  Core()->GetLanguage()->GetString(LNG_GROUP_ENTRY_NAMES, BYTE(type_), &item_name_);
}

Entry::~Entry() {
}

BOOL Entry::CompareAlias(LPCWSTR alias) {
  return alias_.CompareNoCase(alias) == 0 ? TRUE : FALSE;
}

Entry& Entry::operator=(const Entry& list_entry) {
  read_only_ = list_entry.read_only_;
  active_ = list_entry.active_;
  info_ = list_entry.info_;
  alias_ = list_entry.alias_;
  type_ = list_entry.type_;
  description_ = list_entry.description_;
  service_action_id_ = list_entry.service_action_id_;
  return *this;
}

bool Entry::Save(picojson::object& entry_object) {
  return Save(entry_object, FIELD_ALL);
}

bool Entry::Save(picojson::object& entry_object, const EntryFields fields) {
  if ((fields & FIELD_READONLY) > 0) {
    entry_object["read_only"] = picojson::value(read_only_ ? true : false);
  }
  if ((fields & FIELD_ACTIVE) > 0) {
    entry_object["active"] = picojson::value(active_ ? true : false);
  }
  if (alias_.GetLength() > 0 && (fields & FIELD_ALIAS) > 0) {
    entry_object["alias"] = picojson::value(StringUtils::ToUtf8(alias_));
  }
  if (info_.GetLength() > 0 && (fields & FIELD_INFO) > 0) {
    entry_object["info"] = picojson::value(StringUtils::ToUtf8(info_));
  }
  if (description_.GetLength() > 0 && (fields & FIELD_DESCRIPTION) > 0) {
    entry_object["description"] = picojson::value(StringUtils::ToUtf8(description_));
  }
  return true;
}

bool Entry::Load(picojson::object& entry_object) {
  if (!picojson::ValidateEntryFields(entry_object)) {
    return false;
  }
  read_only_ = picojson::getBool(entry_object, "read_only", false);
  active_ = picojson::getBool(entry_object, "active", false);
  alias_ = picojson::getWstring(entry_object, "alias", L"").c_str();
  info_ = picojson::getWstring(entry_object, "info", L"").c_str();
  description_ = picojson::getWstring(entry_object, "description", L"").c_str();
  return true;
}

void Entry::SetActive(const BOOL active) {
  active_ = active;
}

BOOL Entry::IsActive() {
  return active_;
}

void Entry::SetReadOnly(const BOOL read_only) {
  read_only_ = read_only;
}

Entry::Entry(const Entry& list_entry) {
  *this = list_entry;
}

LPCWSTR Entry::GetAlias() {
  return alias_.GetString();
}

void Entry::SetAlias(LPCWSTR new_task_alias) {
  alias_ = new_task_alias;
}

LPCWSTR Entry::GetDescription() {
  return description_.GetString();
}

void Entry::SetDescription(LPCWSTR new_description) {
  description_ = new_description;
}

LPCWSTR Entry::GetInfo() {
  return info_.GetString();
}

void Entry::SetInfo(LPCWSTR info) {
  info_ = info;
}

EntryType Entry::GetType() {
  return type_;
}

BOOL Entry::IsReadOnly() {
  return read_only_;
}

BOOL Entry::IsValid(Entry* entry) {
  BOOL result = FALSE;
  if (dynamic_cast<EntryPointer>(entry) != NULL) {
    result = TRUE;
  }
  return result;
}
