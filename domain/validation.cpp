#include "stdafx.h"

#include <limits>
#include <utility>

#include "model.h"

namespace backup {
namespace domain {
namespace {
// Strict UTF-8: reject NUL, overlong encodings, surrogates and values beyond
// Unicode. No Win32 conversion or active code page is involved.
bool ValidText(const std::string& text) {
  if (text.size() > static_cast<size_t>((std::numeric_limits<int>::max)()))
    return false;
  for (size_t i = 0; i < text.size();) {
    const auto lead = static_cast<unsigned char>(text[i++]);
    if (lead == 0)
      return false;
    if (lead < 0x80)
      continue;
    uint32_t code = 0, minimum = 0;
    size_t remaining = 0;
    if (lead >= 0xc2 && lead <= 0xdf) {
      code = lead & 0x1f;
      minimum = 0x80;
      remaining = 1;
    } else if (lead >= 0xe0 && lead <= 0xef) {
      code = lead & 0x0f;
      minimum = 0x800;
      remaining = 2;
    } else if (lead >= 0xf0 && lead <= 0xf4) {
      code = lead & 7;
      minimum = 0x10000;
      remaining = 3;
    } else
      return false;
    if (remaining > text.size() - i)
      return false;
    while (remaining--) {
      const auto next = static_cast<unsigned char>(text[i++]);
      if ((next & 0xc0) != 0x80)
        return false;
      code = (code << 6) | (next & 0x3f);
    }
    if (code < minimum || code > 0x10ffff || (code >= 0xd800 && code <= 0xdfff))
      return false;
  }
  return true;
}
}  // namespace

bool ValidateFields(const picojson::object& object) {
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
    if (found != object.end() && found->second.get<int64_t>() > UINT32_MAX) {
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
    // Last UTC minute of 2993: CompactTime's persisted calendar has 10 year
    // bits relative to 1970. Unix minute zero is valid (1970-01-01).
    if (found != object.end() && found->second.get<int64_t>() > 538572959LL) {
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
    if (!ValidText(text)) {
      return false;
    }
  }
  return true;
}

}  // namespace domain
}  // namespace backup
