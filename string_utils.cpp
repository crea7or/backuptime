#include "stdafx.h"

#include "string_utils.h"

namespace StringUtils {
std::string ToUtf8(const std::wstring& wstr) {
  if (wstr.empty())
    return std::string();
  int size_needed = WideCharToMultiByte(CP_UTF8, 0, &wstr[0], (int)wstr.size(), NULL, 0, NULL, NULL);
  std::string str_to(size_needed, 0);
  WideCharToMultiByte(CP_UTF8, 0, &wstr[0], (int)wstr.size(), &str_to[0], size_needed, NULL, NULL);
  return str_to;
}

std::string ToUtf8(const wchar_t* wstr) {
  return ToUtf8(std::wstring(wstr));
}

std::wstring FromUtf8(const std::string& str) {
  if (str.empty())
    return std::wstring();
  int size_needed = MultiByteToWideChar(CP_UTF8, 0, &str[0], (int)str.size(), NULL, 0);
  std::wstring wstr_to(size_needed, 0);
  MultiByteToWideChar(CP_UTF8, 0, &str[0], (int)str.size(), &wstr_to[0], size_needed);
  return wstr_to;
}

std::string EscapeAsciiString(const std::string& to_escape) {
  std::string result;
  char buffer[INTERNET_MAX_URL_LENGTH + 1];
  DWORD buffer_size = INTERNET_MAX_URL_LENGTH;
  if (UrlEscapeA(to_escape.c_str(), buffer, &buffer_size, 0) == S_OK && buffer_size > 0) {
    result.assign(buffer, buffer_size);
  }
  return result;
}

std::wstring EscapeWideString(const std::wstring& to_escape) {
  std::wstring result;
  wchar_t buffer[INTERNET_MAX_URL_LENGTH + 1];
  DWORD buffer_size = INTERNET_MAX_URL_LENGTH;
  if (UrlEscapeW(to_escape.c_str(), buffer, &buffer_size, 0) == S_OK && buffer_size > 0) {
    result.assign(buffer, buffer_size);
  }
  return result;
}

bool CompareNoCase(const std::wstring& first, const std::wstring& second) {
  std::wstring first_low(first);
  CharLower(&first_low[0]);
  std::wstring second_low(second);
  CharLower(&second_low[0]);
  return first_low == second_low;
}
}  // namespace StringUtils