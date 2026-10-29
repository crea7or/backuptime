#pragma once

#include <string>

#include <gtest/gtest.h>

// Gives each test its own empty folder under %TEMP% and removes it afterwards,
// read-only files included.
class TempFolderTest : public ::testing::Test {
 protected:

  void SetUp() override;
  void TearDown() override;

  // Absolute path of a file or folder inside the test folder; '/' is accepted.
  std::wstring Path(const std::wstring& relative) const;
  void MakeFolder(const std::wstring& relative) const;
  void WriteText(const std::wstring& relative, const std::string& text) const;
  std::string ReadText(const std::wstring& relative) const;
  bool Exists(const std::wstring& relative) const;

  std::wstring root_;
};

// Last message the application reported, for checking error and success texts.
CString LastMessage();

// Runs the official 7z.exe from the repository with the given arguments; returns its exit
// code and, when output is not null, what it printed.
DWORD RunSevenZip(const std::wstring& arguments, std::string* output = nullptr);
