#pragma once

#include <Windows.h>

#include <string>

namespace backup {
namespace engine {
bool Status(LPCWSTR path, WIN32_FIND_DATA* data);
bool IsDrive(LPCWSTR path);
bool IsDots(LPCWSTR name);
void CompleteSlash(std::wstring* path);
}  // namespace engine
}  // namespace backup
