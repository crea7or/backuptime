#include "stdafx.h"

#include "picojson_utils.h"

#include "domain/model.h"
#include "string_utils.h"

namespace picojson {
bool ValidateEntryFields(const picojson::object& object) {
  return backup::domain::ValidateFields(object);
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
