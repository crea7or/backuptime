#include "stdafx.h"

#include "action_copy.h"
#include "action_delete.h"
#include "test_utils.h"

namespace {
class FileActionsTest : public TempFolderTest {
 protected:

  void SetUp() override {
    TempFolderTest::SetUp();
    MakeFolder(L"src");
    MakeFolder(L"src/sub");
    WriteText(L"src/a.txt", "alpha");
    WriteText(L"src/sub/b.txt", "beta");
  }

  FilesFolder* Folder(const std::wstring& relative, BOOL content_only) {
    FilesFolder* folder = new FilesFolder;
    folder->SetAlias(Path(relative).c_str());
    folder->SetSubFolders(TRUE);
    folder->SetContent(content_only);
    return folder;
  }
};
}  // namespace

TEST_F(FileActionsTest, CopyToEveryDestination) {
  ActionCopy action;
  action.GetSourceFolders()->AddEntry(Folder(L"src", TRUE));
  action.GetDestinationFolders()->AddEntry(Folder(L"first", FALSE));
  action.GetDestinationFolders()->AddEntry(Folder(L"second", FALSE));

  ASSERT_TRUE(action.StartAction(nullptr)) << CStringA(LastMessage()).GetString();

  for (const wchar_t* target : {L"first", L"second"}) {
    EXPECT_EQ("alpha", ReadText(std::wstring(target) + L"/a.txt"));
    EXPECT_EQ("beta", ReadText(std::wstring(target) + L"/sub/b.txt"));
  }
  EXPECT_EQ("alpha", ReadText(L"src/a.txt"));
}

TEST_F(FileActionsTest, CopyOnlyNewSkipsUnchangedFiles) {
  ActionCopy action;
  action.GetSourceFolders()->AddEntry(Folder(L"src", TRUE));
  action.GetDestinationFolders()->AddEntry(Folder(L"dst", FALSE));
  action.SetOptionOnlyNewAndModified(TRUE);
  ASSERT_TRUE(action.StartAction(nullptr));

  // a target edited after the backup is not overwritten while its source is unchanged
  WriteText(L"dst/a.txt", "edited in target");
  {
    HANDLE file = CreateFile(Path(L"dst/a.txt").c_str(), FILE_WRITE_ATTRIBUTES, 0, nullptr, OPEN_EXISTING, 0, nullptr);
    WIN32_FIND_DATA source;
    ASSERT_TRUE(CEFile::GetStatus(Path(L"src/a.txt").c_str(), &source));
    SetFileTime(file, nullptr, nullptr, &source.ftLastWriteTime);
    CloseHandle(file);
  }
  ASSERT_TRUE(action.StartAction(nullptr));

  EXPECT_EQ("edited in target", ReadText(L"dst/a.txt"));
}

TEST_F(FileActionsTest, CopyOnlyNewFillsNewDestination) {
  ActionCopy action;
  action.GetSourceFolders()->AddEntry(Folder(L"src", TRUE));
  action.GetDestinationFolders()->AddEntry(Folder(L"first", FALSE));
  action.SetOptionOnlyNewAndModified(TRUE);
  ASSERT_TRUE(action.StartAction(nullptr));

  // the last backup time is newer than every source file, yet the new target has none of them
  action.GetDestinationFolders()->AddEntry(Folder(L"second", FALSE));
  ASSERT_TRUE(action.StartAction(nullptr)) << CStringA(LastMessage()).GetString();

  EXPECT_EQ("alpha", ReadText(L"second/a.txt"));
  EXPECT_EQ("beta", ReadText(L"second/sub/b.txt"));
}

TEST_F(FileActionsTest, CopyOnlyNewCopiesAddedFileWithOldDate) {
  ActionCopy action;
  action.GetSourceFolders()->AddEntry(Folder(L"src", TRUE));
  action.GetDestinationFolders()->AddEntry(Folder(L"dst", FALSE));
  action.SetOptionOnlyNewAndModified(TRUE);
  ASSERT_TRUE(action.StartAction(nullptr));

  // like a file moved or unpacked into the source: it keeps a modification time from the past
  WriteText(L"src/old.txt", "old");
  {
    HANDLE file = CreateFile(Path(L"src/old.txt").c_str(), FILE_WRITE_ATTRIBUTES, 0, nullptr, OPEN_EXISTING, 0, nullptr);
    FILETIME past = {0, 0x01D00000};  // 2015
    SetFileTime(file, nullptr, nullptr, &past);
    CloseHandle(file);
  }
  ASSERT_TRUE(action.StartAction(nullptr)) << CStringA(LastMessage()).GetString();

  EXPECT_EQ("old", ReadText(L"dst/old.txt"));
}

TEST_F(FileActionsTest, DeleteRemovesFilesAndFolders) {
  ActionDelete action;
  action.GetSourceFolders()->AddEntry(Folder(L"src", TRUE));
  ASSERT_TRUE(SetFileAttributes(Path(L"src/sub/b.txt").c_str(), FILE_ATTRIBUTE_READONLY));

  ASSERT_TRUE(action.StartAction(nullptr)) << CStringA(LastMessage()).GetString();

  EXPECT_FALSE(Exists(L"src/a.txt"));
  EXPECT_FALSE(Exists(L"src/sub/b.txt"));
  EXPECT_FALSE(Exists(L"src/sub"));
  EXPECT_TRUE(Exists(L"src"));  // content only: the folder itself stays
}

TEST_F(FileActionsTest, DeleteKeepsReadOnlyFilesWhenAsked) {
  ActionDelete action;
  action.SetOptionDeleteReadOnly(FALSE);
  action.GetSourceFolders()->AddEntry(Folder(L"src", TRUE));
  ASSERT_TRUE(SetFileAttributes(Path(L"src/sub/b.txt").c_str(), FILE_ATTRIBUTE_READONLY));

  EXPECT_FALSE(action.StartAction(nullptr));

  EXPECT_FALSE(Exists(L"src/a.txt"));
  EXPECT_TRUE(Exists(L"src/sub/b.txt"));
}

TEST_F(FileActionsTest, DeleteFilesOnlyKeepsFolders) {
  ActionDelete action;
  action.SetOptionDeleteFolders(FALSE);
  action.GetSourceFolders()->AddEntry(Folder(L"src", TRUE));

  ASSERT_TRUE(action.StartAction(nullptr));

  EXPECT_FALSE(Exists(L"src/sub/b.txt"));
  EXPECT_TRUE(Exists(L"src/sub"));
}
