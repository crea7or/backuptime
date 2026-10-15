#pragma once

#include "stdafx.h"

#include "picojson_utils.h"

#include "string_utils.h"

namespace picojson {
bool ValidateEntryFields(const picojson::object& object) {
  const char* bool_fields[] = {"read_only",
                               "active",
                               "delete_after_event",
                               "only_new_and_modified",
                               "sync_delete_extra",
                               "sync_replace_read_only",
                               "copy_verify_contents",
                               "copy_allow_decrypted_destination",
                               "content_only",
                               "sub_folders",
                               "delete_folders",
                               "delete_read_only",
                               "filters_exclude_mode",
                               "hibernate",
                               "force"};
  const char* string_fields[] = {"alias", "info", "description", "configuration", "arguments", "device_name_mask"};
  const char* integer_fields[] = {"type",
                                  "last_activation_time",
                                  "event_activation_time",
                                  "week_days_filter",
                                  "periodicity_selected",
                                  "periodicity_value",
                                  "copy_full_source_every_value",
                                  "copy_full_source_every_type",
                                  "backups_since_full_source",
                                  "time_of_last_backup",
                                  "time_of_last_full_backup",
                                  "filters_flags",
                                  "custom_type",
                                  "hkey",
                                  "milliseconds",
                                  "operation",
                                  "device_state",
                                  "message_time",
                                  "message_icon"};
  for (const char* key : bool_fields) {
    const auto found = object.find(key);
    if (found != object.end() && !found->second.is<bool>()) {
      return false;
    }
  }
  for (const char* key : integer_fields) {
    const auto found = object.find(key);
    if (found != object.end() && (!found->second.is<int64_t>() || found->second.get<int64_t>() < 0)) {
      return false;
    }
  }
  const char* dword_fields[] = {
      "periodicity_value", "copy_full_source_every_value", "backups_since_full_source", "filters_flags", "milliseconds"};
  for (const char* key : dword_fields) {
    const auto found = object.find(key);
    if (found != object.end() && found->second.get<int64_t>() > MAXDWORD) {
      return false;
    }
  }
  const std::pair<const char*, int64_t> limits[] = {{"week_days_filter", 127},
                                                    {"periodicity_selected", 5},
                                                    {"copy_full_source_every_type", 3},
                                                    {"custom_type", 2},
                                                    {"hkey", 2},
                                                    {"operation", 2},
                                                    {"device_state", 3},
                                                    {"message_icon", 6}};
  for (const auto& limit : limits) {
    const auto found = object.find(limit.first);
    if (found != object.end() && found->second.get<int64_t>() > limit.second) {
      return false;
    }
  }
  for (const char* key : {"last_activation_time", "event_activation_time"}) {
    const auto found = object.find(key);
    CompactTime validated(0);
    if (found != object.end() && !validated.SetFromMinutes(static_cast<uint64_t>(found->second.get<int64_t>()))) {
      return false;
    }
  }
  const auto message_time = object.find("message_time");
  if (message_time != object.end() && message_time->second.get<int64_t>() > 32535215999LL) {
    return false;
  }
  for (const char* key : string_fields) {
    const auto found = object.find(key);
    if (found == object.end()) {
      continue;
    }
    if (!found->second.is<std::string>()) {
      return false;
    }
    const std::string& text = found->second.get<std::string>();
    if (text.find('\0') != std::string::npos || text.size() > static_cast<size_t>((std::numeric_limits<int>::max)()) ||
        (!text.empty() &&
         MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text.data(), static_cast<int>(text.size()), nullptr, 0) == 0)) {
      return false;
    }
  }
  return true;
}

bool getBool(const picojson::object& obj, const std::string& name, const bool defaultValue) {
  bool result = defaultValue;
  auto boolParamsIter = obj.find(name);
  if (boolParamsIter != obj.end() && boolParamsIter->second.is<bool>()) {
    result = boolParamsIter->second.get<bool>();
  }
  return result;
}

std::string getString(const picojson::object& obj, const std::string& name, const std::string& defaultValue) {
  std::string result(defaultValue);
  auto iter = obj.find(name);
  if (iter != obj.end() && iter->second.is<std::string>()) {
    result = iter->second.get<std::string>();
  }
  return result;
}

std::wstring getWstring(const picojson::object& obj, const std::string& name, const std::wstring& defaultValue) {
  std::wstring result(defaultValue);
  auto iter = obj.find(name);
  if (iter != obj.end() && iter->second.is<std::string>()) {
    result = StringUtils::FromUtf8(iter->second.get<std::string>());
  }
  return result;
}

int64_t getInt64(const picojson::object& obj, const std::string& name, const int64_t& defaultValue) {
  int64_t result = defaultValue;
  auto boolParamsIter = obj.find(name);
  if (boolParamsIter != obj.end() && boolParamsIter->second.is<int64_t>()) {
    result = boolParamsIter->second.get<int64_t>();
  }
  return result;
}
}  // namespace picojson
