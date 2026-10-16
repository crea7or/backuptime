#include "stdafx.h"

#include "system_utils.h"

#include <shellapi.h>

namespace SystemUtils {
// used to add filename to the path with checking the trailing slash
std::wstring PathAppendFileName(const wchar_t* path, const wchar_t* file_name) {
  std::wstring result(path);
  if (result.size() > 0) {
    if (result[result.size() - 1] != L'\\' && result[result.size() - 1] != L'/') {
      result += L'\\';
    }
    result += file_name;
  }
  return result;
}

// used to extract filename from the path
std::wstring GetFileNameFromPath(const wchar_t* file_full_path) {
  wchar_t file_full_name[_MAX_PATH];
  wchar_t file_name[_MAX_FNAME];
  wchar_t file_extension[_MAX_EXT];
  _wsplitpath_s(file_full_path, NULL, 0, NULL, 0, file_name, _MAX_FNAME, file_extension, _MAX_EXT);
  _wmakepath_s(file_full_name, _MAX_PATH, NULL, NULL, file_name, file_extension);
  return std::wstring(file_full_name);
}

std::wstring GetModuleFolder() {
  wchar_t file_path[_MAX_PATH];
  GetModuleFileName(NULL, file_path, _MAX_PATH);
  return std::wstring(GetFolderFromPath(file_path));
}

std::wstring GetFolderFromPath(const wchar_t* file_name) {
  wchar_t file_path[_MAX_PATH];
  wchar_t drive_name[_MAX_DRIVE], path[_MAX_PATH];
  _wsplitpath_s(file_name, drive_name, _MAX_DRIVE, path, _MAX_PATH, NULL, 0, NULL, 0);
  _wmakepath_s(file_path, _MAX_PATH, drive_name, path, NULL, NULL);
  return std::wstring(file_path);
}
}  // namespace SystemUtils