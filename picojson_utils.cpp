#include "stdafx.h"

#include "picojson_utils.h"

#include "domain/model.h"
#include "string_utils.h"

namespace picojson {
bool ValidateEntryFields(const picojson::object& object) {
  return backup::domain::ValidateFields(object);
}

std::wstring getWstring(const picojson::object& obj, const std::string& name, const std::wstring& default_value) {
  std::wstring result(default_value);
  auto iter = obj.find(name);
  if (iter != obj.end() && iter->second.is<std::string>()) {
    result = StringUtils::FromUtf8(iter->second.get<std::string>());
  }
  return result;
}

}  // namespace picojson
