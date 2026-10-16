#include "stdafx.h"

#include "../picojson_utils.h"

namespace picojson {
bool getBool(const picojson::object& obj, const std::string& name, const bool default_value) {
  bool result = default_value;
  auto bool_params_iter = obj.find(name);
  if (bool_params_iter != obj.end() && bool_params_iter->second.is<bool>()) {
    result = bool_params_iter->second.get<bool>();
  }
  return result;
}

std::string getString(const picojson::object& obj, const std::string& name, const std::string& default_value) {
  std::string result(default_value);
  auto iter = obj.find(name);
  if (iter != obj.end() && iter->second.is<std::string>()) {
    result = iter->second.get<std::string>();
  }
  return result;
}

int64_t getInt64(const picojson::object& obj, const std::string& name, const int64_t& default_value) {
  int64_t result = default_value;
  auto bool_params_iter = obj.find(name);
  if (bool_params_iter != obj.end() && bool_params_iter->second.is<int64_t>()) {
    result = bool_params_iter->second.get<int64_t>();
  }
  return result;
}
}  // namespace picojson
