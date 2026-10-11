#pragma once

#include <stddef.h>
#include <stdint.h>

#include <string>

#include "picojson.h"

namespace picojson {
bool getBool(const picojson::object& obj, const std::string& name, const bool defaultValue);

std::string getString(const picojson::object& obj, const std::string& name, const std::string& defaultValue);

std::wstring getWstring(const picojson::object& obj, const std::string& name, const std::wstring& defaultValue);

int64_t getInt64(const picojson::object& obj, const std::string& name, const int64_t& defaultValue);
}  // namespace picojson
