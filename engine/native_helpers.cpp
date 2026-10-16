#include "stdafx.h"

#include "native_helpers.h"

#include <Shlwapi.h>

namespace backup {
namespace engine {
bool Status(LPCWSTR path, WIN32_FIND_DATA* data) {
  if (!path || !data) {
    SetLastError(ERROR_INVALID_PARAMETER);
    return false;
  }
  *data = {};
  WIN32_FILE_ATTRIBUTE_DATA attributes = {};
  if (!path || !GetFileAttributesExW(path, GetFileExInfoStandard, &attributes))
    return false;
  data->dwFileAttributes = attributes.dwFileAttributes;
  data->ftCreationTime = attributes.ftCreationTime;
  data->ftLastAccessTime = attributes.ftLastAccessTime;
  data->ftLastWriteTime = attributes.ftLastWriteTime;
  data->nFileSizeHigh = attributes.nFileSizeHigh;
  data->nFileSizeLow = attributes.nFileSizeLow;
  wcsncpy_s(data->cFileName, PathFindFileNameW(path), _TRUNCATE);
  if ((attributes.dwFileAttributes & (FILE_ATTRIBUTE_OFFLINE | FILE_ATTRIBUTE_RECALL_ON_DATA_ACCESS)) &&
      !(attributes.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) {
    const HANDLE file = CreateFileW(path,
                                    FILE_READ_ATTRIBUTES,
                                    FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                                    nullptr,
                                    OPEN_EXISTING,
                                    FILE_FLAG_OPEN_NO_RECALL,
                                    nullptr);
    if (file == INVALID_HANDLE_VALUE)
      return false;
    LARGE_INTEGER size = {};
    const BOOL result =
        GetFileSizeEx(file, &size) && GetFileTime(file, &data->ftCreationTime, &data->ftLastAccessTime, &data->ftLastWriteTime);
    const DWORD error = GetLastError();
    CloseHandle(file);
    if (!result) {
      SetLastError(error);
      return false;
    }
    data->nFileSizeLow = size.LowPart;
    data->nFileSizeHigh = static_cast<DWORD>(size.HighPart);
  }
  return true;
}

bool IsDrive(LPCWSTR path) {
  if (!path)
    return false;
  const size_t length = wcslen(path);
  if (length == 2 || length == 3)
    return path[1] == L':' && (length == 2 || path[2] == L'\\');
  return length > 4 && path[0] == L'\\' && path[1] == L'\\' && std::count(path, path + length, L'\\') == 3;
}

bool IsDots(LPCWSTR name) {
  return wcscmp(name, L".") == 0 || wcscmp(name, L"..") == 0;
}

void CompleteSlash(std::wstring* path) {
  if (!path->empty() && path->back() != L'\\' && path->back() != L'/')
    path->push_back(L'\\');
}
}  // namespace engine
}  // namespace backup
