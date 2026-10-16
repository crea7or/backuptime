#pragma once

#include <afxwin.h>
#include <objbase.h>

#include <cstdlib>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <vector>

#include "CEFile.h"

#define IDC_TEST_DEPENDENT_BUTTON 1
#define IDC_TEST_ENABLE_CHECKBOX 2
#define IDC_TEST_SCHEDULE_LIST 100
#define IDC_TEST_RICH_EDIT 101
#define IDC_TEST_ACTION_ORDER_LIST 1
#define IDC_TEST_MESSAGE_LIST 1
#define IDC_TEST_LANGUAGE_COMBO 2

namespace test_support {
inline void Require(bool condition, const char* message) {
  if (!condition)
    throw std::runtime_error(std::string("test fixture: ") + message);
}

// Capture expected native DDV prompts only inside explicitly scoped tests.
class ValidationMessages {
 public:

  ValidationMessages() {
    Require(Current() == nullptr, "nested validation message capture");
    Current() = this;
  }

  ~ValidationMessages() {
    Current() = nullptr;
  }

  ValidationMessages(const ValidationMessages&) = delete;
  ValidationMessages& operator=(const ValidationMessages&) = delete;

  static ValidationMessages*& Current() {
    static ValidationMessages* current = nullptr;
    return current;
  }

  std::vector<std::wstring> texts_;
};

inline std::wstring UniqueToken() {
  GUID guid = {};
  wchar_t text[40] = {};
  Require(SUCCEEDED(CoCreateGuid(&guid)) && StringFromGUID2(guid, text, _countof(text)) > 0, "unique token");
  return text;
}

inline std::wstring UniqueDirectory(const wchar_t* label) {
  const std::wstring relative = L"..\\..\\tests\\" + std::wstring(label) + L"-" + UniqueToken();
  wchar_t full[MAX_PATH] = {};
  const DWORD length = GetFullPathName(relative.c_str(), _countof(full), full, nullptr);
  Require(length > 0 && length < _countof(full), "fixture path exceeds buffer");
  Require(CEFile::CreateFolder(L"..\\..\\tests"), "fixture parent directory");
  Require(CreateDirectory(full, nullptr), "exclusive fixture directory creation");
  return full;
}

inline void Write(const std::wstring& path, const std::string& bytes) {
  std::ofstream file(path.c_str(), std::ios::binary | std::ios::trunc);
  file.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
  file.close();
  Require(!file.fail(), "fixture write/close");
}

inline std::string Read(const std::wstring& path) {
  std::ifstream file(path.c_str(), std::ios::binary);
  Require(file.is_open(), "fixture read/open");
  const std::string bytes{std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
  Require(!file.bad(), "fixture read");
  return bytes;
}

class Profile {
 public:

  explicit Profile(const std::wstring& path) : old_(AfxGetApp()->m_pszProfileName) {
    Require(!AfxGetApp()->m_pszRegistryKey, "profile would access registry");
    Write(path, "\xff\xfe");
    auto* replacement = _wcsdup(path.c_str());
    Require(replacement != nullptr, "profile allocation");
    AfxGetApp()->m_pszProfileName = replacement;
  }

  ~Profile() {
    free(const_cast<wchar_t*>(AfxGetApp()->m_pszProfileName));
    AfxGetApp()->m_pszProfileName = old_;
  }

  Profile(const Profile&) = delete;
  Profile& operator=(const Profile&) = delete;

 private:

  LPCWSTR old_;
};

class EnvironmentValue {
 public:

  EnvironmentValue(const std::wstring& name, const wchar_t* value) : name_(name) {
    SetLastError(ERROR_SUCCESS);
    const DWORD size = GetEnvironmentVariable(name.c_str(), nullptr, 0);
    existed_ = size != 0 || GetLastError() != ERROR_ENVVAR_NOT_FOUND;
    if (size) {
      std::vector<wchar_t> previous(size);
      Require(GetEnvironmentVariable(name.c_str(), previous.data(), size) == size - 1, "environment snapshot");
      previous_ = previous.data();
    }
    Require(SetEnvironmentVariable(name.c_str(), value), "environment setup");
  }

  ~EnvironmentValue() {
    SetEnvironmentVariable(name_.c_str(), existed_ ? previous_.c_str() : nullptr);
  }

  EnvironmentValue(const EnvironmentValue&) = delete;
  EnvironmentValue& operator=(const EnvironmentValue&) = delete;

 private:

  std::wstring name_, previous_;
  bool existed_ = false;
};
}  // namespace test_support
