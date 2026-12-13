#include "stdafx.h"

#include "test_utils.h"

#include <algorithm>
#include <fstream>
#include <iterator>

namespace {
void RemoveTree(const std::wstring& path) {
  WIN32_FIND_DATA data;
  HANDLE find = FindFirstFile((path + L"\\*").c_str(), &data);
  if (find != INVALID_HANDLE_VALUE) {
    do {
      if (CEFile::IsDots(data.cFileName)) {
        continue;
      }
      const std::wstring child = path + L"\\" + data.cFileName;
      SetFileAttributes(child.c_str(), FILE_ATTRIBUTE_NORMAL);
      if (data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
        RemoveTree(child);
      } else {
        DeleteFile(child.c_str());
      }
    } while (FindNextFile(find, &data));
    FindClose(find);
  }
  RemoveDirectory(path.c_str());
}
}  // namespace

void TempFolderTest::SetUp() {
  wchar_t temp[MAX_PATH];
  ASSERT_NE(0u, GetTempPath(MAX_PATH, temp));
  const ::testing::TestInfo* info = ::testing::UnitTest::GetInstance()->current_test_info();
  CString name;
  name.Format(L"%sbackup_tests_%S_%S_%lu", temp, info->test_case_name(), info->name(), GetCurrentProcessId());
  root_ = name.GetString();
  RemoveTree(root_);
  ASSERT_TRUE(CreateDirectory(root_.c_str(), nullptr)) << "cannot create " << CStringA(root_.c_str()).GetString();
}

void TempFolderTest::TearDown() {
  RemoveTree(root_);
}

std::wstring TempFolderTest::Path(const std::wstring& relative) const {
  std::wstring path = root_ + L"\\" + relative;
  std::replace(path.begin(), path.end(), L'/', L'\\');
  return path;
}

void TempFolderTest::MakeFolder(const std::wstring& relative) const {
  ASSERT_TRUE(CreateDirectory(Path(relative).c_str(), nullptr));
}

void TempFolderTest::WriteText(const std::wstring& relative, const std::string& text) const {
  std::ofstream file(Path(relative), std::ios::binary);
  file << text;
}

std::string TempFolderTest::ReadText(const std::wstring& relative) const {
  std::ifstream file(Path(relative), std::ios::binary);
  if (!file) {
    return "<missing>";
  }
  return std::string(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
}

bool TempFolderTest::Exists(const std::wstring& relative) const {
  return GetFileAttributes(Path(relative).c_str()) != INVALID_FILE_ATTRIBUTES;
}

DWORD RunSevenZip(const std::wstring& arguments, std::string* output) {
  wchar_t module[MAX_PATH];
  GetModuleFileName(nullptr, module, MAX_PATH);
  PathRemoveFileSpec(module);  // x64\<Configuration>
  const std::wstring tool = std::wstring(module) + L"\\..\\..\\7zip\\runtime\\x64\\7z.exe";
  std::wstring command = L"\"" + tool + L"\" " + arguments;

  SECURITY_ATTRIBUTES inherit = {sizeof(inherit), nullptr, TRUE};
  HANDLE read_end = nullptr, write_end = nullptr;
  if (!CreatePipe(&read_end, &write_end, &inherit, 0)) {
    return DWORD(-1);
  }
  SetHandleInformation(read_end, HANDLE_FLAG_INHERIT, 0);
  STARTUPINFO startup = {sizeof(startup)};
  startup.dwFlags = STARTF_USESTDHANDLES;
  startup.hStdOutput = write_end;
  startup.hStdError = write_end;
  PROCESS_INFORMATION process = {};
  const BOOL started =
      CreateProcess(nullptr, &command[0], nullptr, nullptr, TRUE, CREATE_NO_WINDOW, nullptr, nullptr, &startup, &process);
  CloseHandle(write_end);
  std::string text;
  char buffer[4096];
  DWORD read = 0;
  while (started && ReadFile(read_end, buffer, sizeof(buffer), &read, nullptr) && read > 0) {
    text.append(buffer, read);
  }
  CloseHandle(read_end);
  if (!started) {
    return DWORD(-1);
  }
  WaitForSingleObject(process.hProcess, INFINITE);
  DWORD code = DWORD(-1);
  GetExitCodeProcess(process.hProcess, &code);
  CloseHandle(process.hThread);
  CloseHandle(process.hProcess);
  if (output) {
    *output = text;
  }
  return code;
}

CString LastMessage() {
  const int count = Core()->GetMessages()->GetEntriesCount();
  if (count == 0) {
    return CString();
  }
  LPMESSAGE message = static_cast<LPMESSAGE>(Core()->GetMessages()->GetEntry(count - 1));
  return message->GetDescription();  // the alias holds the time, the description the text
}
