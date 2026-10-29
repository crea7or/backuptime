#include "stdafx.h"

#include "7zip/seven_zip_archive.h"
#include "test_utils.h"

namespace {
class SevenZipArchiveTest : public TempFolderTest {
 protected:

  // Runs the official 7z.exe from the repository and returns its exit code.
  DWORD RunSevenZip(const std::wstring& arguments) {
    wchar_t module[MAX_PATH];
    GetModuleFileName(nullptr, module, MAX_PATH);
    PathRemoveFileSpec(module);  // x64\<Configuration>
    std::wstring tool = std::wstring(module) + L"\\..\\..\\7zip\\runtime\\x64\\7z.exe";
    std::wstring command = L"\"" + tool + L"\" " + arguments;
    STARTUPINFO startup = {sizeof(startup)};
    startup.dwFlags = STARTF_USESHOWWINDOW;
    startup.wShowWindow = SW_HIDE;
    PROCESS_INFORMATION process = {};
    if (!CreateProcess(nullptr, &command[0], nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, nullptr, &startup, &process)) {
      return DWORD(-1);
    }
    WaitForSingleObject(process.hProcess, INFINITE);
    DWORD code = DWORD(-1);
    GetExitCodeProcess(process.hProcess, &code);
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    return code;
  }
};
}  // namespace

TEST_F(SevenZipArchiveTest, CreatesArchiveThatExtractsIdentically) {
  MakeFolder(L"src");
  WriteText(L"src/a.txt", "hello backup");
  std::string big(3 * 1024 * 1024, '\0');
  for (size_t i = 0; i < big.size(); ++i) {
    big[i] = char((i * 2654435761u) >> 13);
  }
  WriteText(L"src/big.bin", big);
  WriteText(L"src/\x0444\x0430\x0439\x043B \x00FC.txt", "unicode");

  CE7Zip archive;
  ASSERT_TRUE(archive.AddFileToArchive(L"a.txt", Path(L"src/a.txt").c_str()));
  ASSERT_TRUE(archive.AddFileToArchive(L"sub\\big.bin", Path(L"src/big.bin").c_str()));
  ASSERT_TRUE(archive.AddFileToArchive(L"\x0444\x0430\x0439\x043B \x00FC.txt", Path(L"src/\x0444\x0430\x0439\x043B \x00FC.txt").c_str()));
  ASSERT_TRUE(archive.CloseArhive(Path(L"out.7z").c_str()));

  EXPECT_EQ(0u, RunSevenZip(L"t \"" + Path(L"out.7z") + L"\""));
  ASSERT_EQ(0u, RunSevenZip(L"x \"" + Path(L"out.7z") + L"\" -y \"-o" + Path(L"x") + L"\""));
  EXPECT_EQ("hello backup", ReadText(L"x/a.txt"));
  EXPECT_TRUE(ReadText(L"x/sub/big.bin") == big);
  EXPECT_EQ("unicode", ReadText(L"x/\x0444\x0430\x0439\x043B \x00FC.txt"));
}

TEST_F(SevenZipArchiveTest, RejectsMissingSourceFile) {
  CE7Zip archive;
  EXPECT_FALSE(archive.AddFileToArchive(L"nope.txt", Path(L"nope.txt").c_str()));
  EXPECT_FALSE(archive.AddFileToArchive(L"null.txt", nullptr));
}

TEST_F(SevenZipArchiveTest, FailsWhenSourceDisappearsBeforeClose) {
  WriteText(L"gone.txt", "soon deleted");
  CE7Zip archive;
  ASSERT_TRUE(archive.AddFileToArchive(L"gone.txt", Path(L"gone.txt").c_str()));
  ASSERT_TRUE(DeleteFile(Path(L"gone.txt").c_str()));

  EXPECT_FALSE(archive.CloseArhive(Path(L"out.7z").c_str()));
}
