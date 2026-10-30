#include "stdafx.h"

#include "action_copy.h"
#include "action_sync.h"
#include "gitignore.h"
#include "test_utils.h"

namespace {
// Runs a command line through cmd.exe and returns its exit code.
DWORD RunCommand(const std::wstring& command) {
  std::wstring line = L"cmd.exe /c " + command;
  STARTUPINFO startup = {sizeof(startup)};
  PROCESS_INFORMATION process = {};
  if (!CreateProcess(nullptr, &line[0], nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, nullptr, &startup, &process)) {
    return DWORD(-1);
  }
  WaitForSingleObject(process.hProcess, INFINITE);
  DWORD code = DWORD(-1);
  GetExitCodeProcess(process.hProcess, &code);
  CloseHandle(process.hThread);
  CloseHandle(process.hProcess);
  return code;
}

// True when some message logged since `from` contains `text`.
bool Logged(int from, const wchar_t* text) {
  for (int index = from; index < Core()->GetMessages()->GetEntriesCount(); ++index) {
    if (CString(Core()->GetMessages()->GetEntry(index)->GetDescription()).Find(text) != -1) {
      return true;
    }
  }
  return false;
}

int LogPosition() {
  return Core()->GetMessages()->GetEntriesCount();
}

class LoggingTest : public TempFolderTest {
 protected:

  FilesFolder* Folder(const std::wstring& path, BOOL content_only, bool gitignore = false) {
    FilesFolder* folder = new FilesFolder;
    folder->SetAlias(path.c_str());
    folder->SetSubFolders(TRUE);
    folder->SetContent(content_only);
    folder->GetFilters()->SetRespectGitIgnore(gitignore);
    return folder;
  }
};

// Maps a folder to a free drive letter for the lifetime of the object.
class SubstDrive {
 public:

  explicit SubstDrive(const std::wstring& folder) {
    const DWORD used = GetLogicalDrives();
    for (wchar_t letter = L'Z'; letter > L'F'; --letter) {
      if (!(used & (1u << (letter - L'A')))) {
        drive_ = std::wstring(1, letter) + L":";
        break;
      }
    }
    if (!drive_.empty() && RunCommand(L"subst " + drive_ + L" \"" + folder + L"\"") != 0) {
      drive_.clear();
    }
  }

  ~SubstDrive() {
    if (!drive_.empty()) {
      RunCommand(L"subst " + drive_ + L" /D");
    }
  }

  // "X:\"
  std::wstring Root() const {
    return drive_.empty() ? L"" : drive_ + L"\\";
  }

 private:

  std::wstring drive_;
};
}  // namespace

TEST(GitIgnorePaths, DriveRootIsInsideItself) {
  // The root folder "E:\" was not found inside "E:\", which stopped every copy from a drive root.
  std::wstring relative = L"x";
  ASSERT_TRUE(GitIgnore::RelativePath(L"E:\\", L"E:\\", &relative));
  EXPECT_EQ(L"", relative);
  ASSERT_TRUE(GitIgnore::RelativePath(L"E:\\", L"E:", &relative));
  ASSERT_TRUE(GitIgnore::RelativePath(L"E:\\", L"E:\\Data\\a.txt", &relative));
  EXPECT_EQ(L"Data\\a.txt", relative);
  EXPECT_FALSE(GitIgnore::RelativePath(L"E:\\", L"F:\\Data", &relative));
}

TEST_F(LoggingTest, CopyFromDriveRootWithGitIgnore) {
  // The reported schedule: E:\ (whole drive, not only the content) to a folder, .gitignore on.
  MakeFolder(L"drive");
  MakeFolder(L"drive/project");
  WriteText(L"drive/.gitignore", "*.tmp\n");
  WriteText(L"drive/project/main.cpp", "main");
  WriteText(L"drive/project/scratch.tmp", "noise");
  SubstDrive drive(Path(L"drive"));
  ASSERT_FALSE(drive.Root().empty()) << "no free drive letter for subst";

  ActionCopy action;
  action.GetSourceFolders()->AddEntry(Folder(drive.Root(), FALSE, true));
  action.GetDestinationFolders()->AddEntry(Folder(Path(L"dst"), FALSE));
  const int from = LogPosition();

  ASSERT_TRUE(action.StartAction(nullptr)) << CStringA(LastMessage()).GetString();

  EXPECT_EQ("main", ReadText(L"dst/project/main.cpp"));
  EXPECT_FALSE(Exists(L"dst/project/scratch.tmp"));
  EXPECT_TRUE(Logged(from, L"Copy from: "));
  EXPECT_TRUE(Logged(from, L"1 by .gitignore"));
}

TEST_F(LoggingTest, UnreadableFolderIsReportedNotFatal) {
  MakeFolder(L"src");
  MakeFolder(L"src/locked");
  WriteText(L"src/ok.txt", "ok");
  ASSERT_EQ(0u, RunCommand(L"icacls \"" + Path(L"src/locked") + L"\" /deny *S-1-1-0:(RD) >nul"));

  ActionCopy action;
  action.GetSourceFolders()->AddEntry(Folder(Path(L"src"), TRUE));
  action.GetDestinationFolders()->AddEntry(Folder(Path(L"dst"), FALSE));
  const int from = LogPosition();
  const BOOL result = action.StartAction(nullptr);
  RunCommand(L"icacls \"" + Path(L"src/locked") + L"\" /remove:d *S-1-1-0 >nul");

  EXPECT_TRUE(result);
  EXPECT_EQ("ok", ReadText(L"dst/ok.txt"));
  EXPECT_TRUE(Logged(from, L"1 folders could not be read"));
  EXPECT_TRUE(Logged(from, L"locked: Access is denied"));
}

TEST_F(LoggingTest, FilteredSystemFolderIsNotOpened) {
  // "System Volume Information" was opened, then reported as unreadable, despite "filter system"
  MakeFolder(L"src");
  MakeFolder(L"src/locked");
  WriteText(L"src/ok.txt", "ok");
  ASSERT_EQ(0u, RunCommand(L"icacls \"" + Path(L"src/locked") + L"\" /deny *S-1-1-0:(RD) >nul"));
  ASSERT_TRUE(SetFileAttributes(Path(L"src/locked").c_str(), FILE_ATTRIBUTE_SYSTEM | FILE_ATTRIBUTE_HIDDEN));

  ActionCopy action;
  FilesFolder* source = Folder(Path(L"src"), TRUE);
  source->GetFilters()->GetFlags()->SetFlag(enFILTERS_SYSTEM, TRUE);
  action.GetSourceFolders()->AddEntry(source);
  action.GetDestinationFolders()->AddEntry(Folder(Path(L"dst"), FALSE));
  const int from = LogPosition();
  const BOOL result = action.StartAction(nullptr);
  SetFileAttributes(Path(L"src/locked").c_str(), FILE_ATTRIBUTE_NORMAL);
  RunCommand(L"icacls \"" + Path(L"src/locked") + L"\" /remove:d *S-1-1-0 >nul");

  EXPECT_TRUE(result);
  EXPECT_EQ("ok", ReadText(L"dst/ok.txt"));
  EXPECT_FALSE(Logged(from, L"could not be read"));
  EXPECT_TRUE(Logged(from, L"Left out: 1 by filters"));
  EXPECT_TRUE(Logged(from, L"exclude filters: 0, system,"));
}

TEST_F(LoggingTest, FolderLinksAreNotFollowed) {
  // A junction back to its own parent made the scan endless.
  MakeFolder(L"src");
  WriteText(L"src/a.txt", "a");
  ASSERT_EQ(0u, RunCommand(L"mklink /J \"" + Path(L"src/loop") + L"\" \"" + Path(L"src") + L"\" >nul"));

  ActionCopy action;
  action.GetSourceFolders()->AddEntry(Folder(Path(L"src"), TRUE));
  action.GetDestinationFolders()->AddEntry(Folder(Path(L"dst"), FALSE));
  const int from = LogPosition();

  ASSERT_TRUE(action.StartAction(nullptr));
  RemoveDirectory(Path(L"src/loop").c_str());

  EXPECT_EQ("a", ReadText(L"dst/a.txt"));
  EXPECT_FALSE(Exists(L"dst/loop"));
  EXPECT_TRUE(Logged(from, L"1 folder links"));
}

TEST_F(LoggingTest, CopyFailureNamesTheReason) {
  MakeFolder(L"src");
  MakeFolder(L"dst");
  WriteText(L"src/a.txt", "new");
  WriteText(L"dst/a.txt", "old");
  {
    // both files were written within one clock tick; make the target clearly older
    HANDLE target = CreateFile(Path(L"dst/a.txt").c_str(), FILE_WRITE_ATTRIBUTES, 0, nullptr, OPEN_EXISTING, 0, nullptr);
    FILETIME old_time = {0, 30000000};
    SetFileTime(target, nullptr, nullptr, &old_time);
    CloseHandle(target);
  }
  HANDLE busy = CreateFile(Path(L"dst/a.txt").c_str(), GENERIC_READ, 0, nullptr, OPEN_EXISTING, 0, nullptr);
  ASSERT_NE(INVALID_HANDLE_VALUE, busy);

  ActionCopy action;
  action.GetSourceFolders()->AddEntry(Folder(Path(L"src"), TRUE));
  action.GetDestinationFolders()->AddEntry(Folder(Path(L"dst"), FALSE));
  const int from = LogPosition();
  const BOOL result = action.StartAction(nullptr);
  CloseHandle(busy);

  EXPECT_FALSE(result);
  EXPECT_TRUE(Logged(from, L"Cannot copy "));
  EXPECT_TRUE(Logged(from, L"error 32"));  // used by another process
}

TEST_F(LoggingTest, SyncNamesWhyItStopped) {
  MakeFolder(L"src");
  WriteText(L"src/a.txt", "a");
  ASSERT_EQ(0u, RunCommand(L"mklink /J \"" + Path(L"src/link") + L"\" \"" + Path(L"src") + L"\" >nul"));

  ActionSync action;
  action.GetSourceFolders()->AddEntry(Folder(Path(L"src"), TRUE));
  action.GetDestinationFolders()->AddEntry(Folder(Path(L"dst"), FALSE));
  int from = LogPosition();
  EXPECT_FALSE(action.StartAction(nullptr));
  EXPECT_TRUE(Logged(from, L"links, junctions and mount points"));
  EXPECT_TRUE(Logged(from, L"src\\link"));
  RemoveDirectory(Path(L"src/link").c_str());

  ActionSync nested;
  nested.GetSourceFolders()->AddEntry(Folder(Path(L"src"), TRUE));
  nested.GetDestinationFolders()->AddEntry(Folder(Path(L"src/inside"), FALSE));
  from = LogPosition();
  EXPECT_FALSE(nested.StartAction(nullptr));
  EXPECT_TRUE(Logged(from, L"source and target overlap"));
}

TEST_F(LoggingTest, SyncSummaryCountsWhatHappened) {
  MakeFolder(L"src");
  MakeFolder(L"dst");
  WriteText(L"src/a.txt", "a");
  WriteText(L"dst/extra.txt", "x");
  ActionSync action;
  action.GetSourceFolders()->AddEntry(Folder(Path(L"src"), TRUE));
  action.GetDestinationFolders()->AddEntry(Folder(Path(L"dst"), FALSE));
  const int from = LogPosition();

  ASSERT_TRUE(action.StartAction(nullptr));

  EXPECT_TRUE(Logged(from, L"1 copied, 0 unchanged, 1 deleted, 0 failed"));
}

TEST(TimeFormat, SecondsMinutesHours) {
  CString text;
  CEHelper::MakeTimeSizeString(&text, 1);
  EXPECT_STREQ(L"0.00", text);  // was "0.1."
  CEHelper::MakeTimeSizeString(&text, 100);
  EXPECT_STREQ(L"0.10", text);
  CEHelper::MakeTimeSizeString(&text, 59990);
  EXPECT_STREQ(L"59.99", text);
  CEHelper::MakeTimeSizeString(&text, 65420);
  EXPECT_STREQ(L"1:05.42", text);
  CEHelper::MakeTimeSizeString(&text, 7207000);
  EXPECT_STREQ(L"2:00:07.00", text);
}
