#include "stdafx.h"

#include "runtime.h"

#include <Shlwapi.h>

#include <chrono>
#include <ctime>
#include <thread>

#include "../7zip/CE7Zip.h"
#include "native_helpers.h"

namespace backup {
namespace engine {
namespace {
void Sanitize(std::wstring* text) {
  std::wstring result;
  for (wchar_t value : *text) {
    switch (value) {
      case L':':
      case L'/':
      case L'\\':
      case L'|':
      case L'?':
        result += L'-';
        break;
      case L'<':
        result += L"( ";
        break;
      case L'>':
        result += L" )";
        break;
      case L'"':
        result += L'\'';
        break;
      case L'*':
        result += L'+';
        break;
      default:
        result += value;
    }
  }
  *text = std::move(result);
}

bool Format(const std::wstring& format, std::wstring* text) {
  // Reject unsupported conversions before entering the CRT's invalid-parameter
  // handler. A malformed user format must fail an action, never terminate it.
  const std::wstring conversions = L"aAbBcCdDeFgGhHIjmMnprRStTuUVwWxXyYzZ%";
  for (size_t i = 0; i < format.size(); ++i) {
    if (format[i] != L'%')
      continue;
    if (++i == format.size())
      return false;
    if (format[i] == L'#' && ++i == format.size())
      return false;
    if (conversions.find(format[i]) == std::wstring::npos)
      return false;
  }
  if (format.empty()) {
    text->clear();
    return true;
  }
  const std::time_t now = std::time(nullptr);
  std::tm local = {};
  if (localtime_s(&local, &now))
    return false;
  wchar_t buffer[16384] = {};
  const auto count = std::wcsftime(buffer, std::size(buffer), format.c_str(), &local);
  if (!count)
    return false;
  text->assign(buffer, count);
  Sanitize(text);
  return true;
}

bool Expand(const std::wstring& value, std::wstring* output) {
  const DWORD size = ExpandEnvironmentStringsW(value.c_str(), nullptr, 0);
  if (!size || size > 32768)
    return false;
  std::vector<wchar_t> buffer(size);
  const DWORD written = ExpandEnvironmentStringsW(value.c_str(), buffer.data(), size);
  if (!written || written > size)
    return false;
  output->assign(buffer.data());
  return true;
}
}  // namespace

std::wstring Text(const picojson::object& fields, const char* key) {
  const auto utf8 = picojson::getString(fields, key, "");
  if (utf8.empty())
    return {};
  const int size = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, utf8.data(), static_cast<int>(utf8.size()), nullptr, 0);
  if (!size)
    return {};
  std::wstring text(static_cast<size_t>(size), L'\0');
  if (!MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, utf8.data(), static_cast<int>(utf8.size()), &text[0], size))
    return {};
  return text;
}

FILETIME WindowsRuntime::Now() {
  FILETIME now;
  GetSystemTimeAsFileTime(&now);
  return now;
}

bool WindowsRuntime::ResolveFolder(const domain::Definition& folder, const EventContext& event, std::wstring* path) {
  const auto& fields = folder.fields();
  if (!path || !domain::IsMember(folder.kind(), domain::Group::folders))
    return false;
  if (folder.kind() == domain::Kind::folder) {
    *path = Text(fields, "alias");
    return !path->empty();
  }
  std::wstring base = Text(fields, "description"), suffix;
  const auto configuration = Text(fields, "configuration");
  if (folder.kind() == domain::Kind::dynamic_folder) {
    if (!Format(configuration, &suffix))
      return false;
    CompleteSlash(&base);
    *path = base + suffix;
    return !path->empty();
  }
  switch (picojson::getInt64(fields, "custom_type", 0)) {
    case 0: {
      // Environment expansion is resolved in the executing process, never by a UI
      // or the broker on behalf of another owner.
      return Expand(configuration, path) && !path->empty();
    }
    case 1: {
      const HKEY roots[] = {HKEY_CURRENT_USER, HKEY_LOCAL_MACHINE, HKEY_CLASSES_ROOT};
      const auto root = picojson::getInt64(fields, "hkey", 0);
      if (root < 0 || root > 2)
        return false;
      // Legacy configuration stores the key; description stores the value name.
      HKEY key = nullptr;
      if (RegOpenKeyExW(roots[root], configuration.c_str(), 0, KEY_QUERY_VALUE, &key) != ERROR_SUCCESS)
        return false;

      struct KeyCloser {
        HKEY key;

        ~KeyCloser() {
          RegCloseKey(key);
        }
      } close{key};

      DWORD type = 0, size = 0;
      if (RegQueryValueExW(key, base.c_str(), nullptr, &type, nullptr, &size) != ERROR_SUCCESS ||
          (type != REG_SZ && type != REG_EXPAND_SZ) || size > 65536 || size % sizeof(wchar_t))
        return false;
      std::vector<wchar_t> buffer(size / sizeof(wchar_t) + 1, L'\0');
      const DWORD expected = type;
      if (RegQueryValueExW(key, base.c_str(), nullptr, &type, reinterpret_cast<BYTE*>(buffer.data()), &size) != ERROR_SUCCESS ||
          type != expected || size > (buffer.size() - 1) * sizeof(wchar_t) || size % sizeof(wchar_t))
        return false;
      const std::wstring value(buffer.data());
      return type == REG_EXPAND_SZ ? Expand(value, path) : (*path = value, !path->empty());
    }
    case 2: {
      if (event.device_path.size() != 3 || event.device_path[1] != L':' || event.device_path[2] != L'\\' ||
          !((event.device_path[0] >= L'A' && event.device_path[0] <= L'Z') ||
            (event.device_path[0] >= L'a' && event.device_path[0] <= L'z')))
        return false;
      if (configuration.find(L':') != std::wstring::npos ||
          (!configuration.empty() && (configuration[0] == L'/' || configuration[0] == L'\\')))
        return false;
      std::wstring relative = configuration;
      std::replace(relative.begin(), relative.end(), L'/', L'\\');
      size_t start = 0;
      while (start <= relative.size()) {
        const auto end = relative.find(L'\\', start);
        if (relative.substr(start, end == std::wstring::npos ? end : end - start) == L"..")
          return false;
        if (end == std::wstring::npos)
          break;
        start = end + 1;
      }
      *path = event.device_path + relative;
      return true;
    }
  }
  return false;
}

bool WindowsRuntime::ArchiveName(const domain::Definition& action, std::wstring* name) {
  return FormatArchiveName(Text(action.fields(), "info"), name);
}

bool FormatArchiveName(const std::wstring& pattern, std::wstring* name) {
  if (!name || !Format(pattern, name))
    return false;
  if (name->empty())
    *name = L"Untitled";
  *name += L".7z";
  return true;
}

bool WindowsRuntime::WriteArchive(CE7Zip* archive, LPCWSTR path) {
  if (archive_library_.empty()) {
    SetLastError(ERROR_MOD_NOT_FOUND);
    return false;
  }
  std::wstring library;
  if (!file_ops::OrdinaryPath(archive_library_.c_str(), &library)) {
    SetLastError(ERROR_INVALID_NAME);
    return false;
  }
  return archive->CloseArhive(path, library.c_str()) != FALSE;
}

bool WindowsRuntime::Wait(DWORD milliseconds, const Cancellation& cancellation) {
  const auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(milliseconds);
  while (!cancellation.IsCancelled()) {
    const auto now = std::chrono::steady_clock::now();
    if (now >= deadline)
      return true;
    std::this_thread::sleep_for(std::min(deadline - now, std::chrono::steady_clock::duration(std::chrono::milliseconds(25))));
  }
  SetLastError(ERROR_CANCELLED);
  return false;
}

ResolvedFolder::ResolvedFolder(const domain::Definition& definition, std::wstring path) : path_(std::move(path)) {
  const auto& fields = definition.fields();
  flags_ = static_cast<DWORD>(picojson::getInt64(fields, "filters_flags", 0));
  content_ = picojson::getBool(fields, "content_only", false);
  recursive_ = picojson::getBool(fields, "sub_folders", false);
  exclude_ = picojson::getBool(fields, "filters_exclude_mode", true);
  for (const auto& filter : definition.children("filters"))
    masks_.push_back(Text(filter.fields(), "alias"));
}

BOOL ResolvedFolder::Accept(WIN32_FIND_DATA* data) {
  bool match = ((flags_ & 2) && (data->dwFileAttributes & FILE_ATTRIBUTE_HIDDEN)) ||
               ((flags_ & 4) && (data->dwFileAttributes & FILE_ATTRIBUTE_SYSTEM)) ||
               ((flags_ & 8) && (data->dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT));
  for (const auto& mask : masks_)
    match = match || PathMatchSpecW(data->cFileName, mask.c_str()) != FALSE;
  return exclude_ ? !match : match;
}
}  // namespace engine
}  // namespace backup
