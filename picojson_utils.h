#pragma once

#include <stddef.h>
#include <stdint.h>

#include <string>

#include "picojson.h"

namespace picojson {
// Validate optional known fields without silently coercing corrupt values.
bool ValidateEntryFields(const picojson::object& object);
bool getBool(const picojson::object& obj, const std::string& name, const bool default_value);

std::string getString(const picojson::object& obj, const std::string& name, const std::string& default_value);

std::wstring getWstring(const picojson::object& obj, const std::string& name, const std::wstring& default_value);

int64_t getInt64(const picojson::object& obj, const std::string& name, const int64_t& default_value);
}  // namespace picojson
