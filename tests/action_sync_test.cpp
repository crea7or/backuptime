#include "stdafx.h"

#include "action_sync.h"
#include "test_utils.h"

namespace {
class ActionSyncTest : public TempFolderTest {
 protected:

  void SetUp() override {
    TempFolderTest::SetUp();
    MakeFolder(L"src");
    MakeFolder(L"src/sub");
    WriteText(L"src/a.txt", "alpha");
    WriteText(L"src/sub/b.txt", "beta");
    MakeFolder(L"dst");
    SetPair(L"src", L"dst");
    action_.SetOptionOnlyNewAndModified(FALSE);
  }

  void SetPair(const std::wstring& source, const std::wstring& target) {
    action_.GetSourceFolders()->DeleteAll();
    action_.GetDestinationFolders()->DeleteAll();
    FilesFolder* from = new FilesFolder;
    from->SetAlias(Path(source).c_str());
    from->SetSubFolders(TRUE);
    FilesFolder* to = new FilesFolder;
    to->SetAlias(Path(target).c_str());
    action_.GetSourceFolders()->AddEntry(from);
    action_.GetDestinationFolders()->AddEntry(to);
  }

  BOOL Run() {
    return action_.StartAction(nullptr);
  }

  ActionSync action_;
};
}  // namespace

TEST_F(ActionSyncTest, NewActionUsesLanguageTexts) {
  ActionSync action;
  EXPECT_STREQ(L"Sync files", action.GetAlias());
  EXPECT_TRUE(action.GetDeleteExtra());
  EXPECT_FALSE(action.GetReplaceReadOnly());
  EXPECT_TRUE(action.GetOptionOnlyNewAndModified());
}

TEST_F(ActionSyncTest, MirrorsSourceIntoTarget) {
  WriteText(L"dst/a.txt", "stale content");
  WriteText(L"dst/extra.txt", "old extra");

  ASSERT_TRUE(Run()) << CStringA(LastMessage()).GetString();

  EXPECT_EQ("alpha", ReadText(L"dst/a.txt"));
  EXPECT_EQ("beta", ReadText(L"dst/sub/b.txt"));
  EXPECT_FALSE(Exists(L"dst/extra.txt"));
  EXPECT_NE(-1, LastMessage().Find(L"Files synchronized"));
}

TEST_F(ActionSyncTest, NeverChangesSource) {
  WriteText(L"dst/a.txt", "target edit");
  WriteText(L"dst/only_in_target.txt", "x");

  ASSERT_TRUE(Run());

  EXPECT_EQ("alpha", ReadText(L"src/a.txt"));
  EXPECT_EQ("beta", ReadText(L"src/sub/b.txt"));
  EXPECT_FALSE(Exists(L"src/only_in_target.txt"));
}

TEST_F(ActionSyncTest, KeepsTargetExtrasWhenDeletionIsOff) {
  WriteText(L"dst/keep.txt", "keep me");
  action_.SetDeleteExtra(FALSE);

  ASSERT_TRUE(Run());

  EXPECT_EQ("keep me", ReadText(L"dst/keep.txt"));
}

TEST_F(ActionSyncTest, ReadOnlyTargetFileNeedsPermission) {
  WriteText(L"dst/ro.txt", "read only");
  ASSERT_TRUE(SetFileAttributes(Path(L"dst/ro.txt").c_str(), FILE_ATTRIBUTE_READONLY));

  EXPECT_FALSE(Run());
  EXPECT_TRUE(Exists(L"dst/ro.txt"));
  EXPECT_NE(-1, LastMessage().Find(L"Sync failed"));

  action_.SetReplaceReadOnly(TRUE);
  EXPECT_TRUE(Run());
  EXPECT_FALSE(Exists(L"dst/ro.txt"));
}

TEST_F(ActionSyncTest, RejectsTargetInsideSource) {
  SetPair(L"src", L"src/sub/nested");

  EXPECT_FALSE(Run());
  EXPECT_FALSE(Exists(L"src/sub/nested"));
}

TEST_F(ActionSyncTest, RejectsSourceInsideTarget) {
  SetPair(L"src/sub", L"src");

  EXPECT_FALSE(Run());
  EXPECT_EQ("alpha", ReadText(L"src/a.txt"));
}

TEST_F(ActionSyncTest, RejectsFileFolderConflict) {
  WriteText(L"dst/sub", "a file where source has a folder");

  EXPECT_FALSE(Run());
  EXPECT_EQ("a file where source has a folder", ReadText(L"dst/sub"));
}

TEST_F(ActionSyncTest, CopiesNewFilesInModifiedOnlyMode) {
  ASSERT_TRUE(Run());
  WriteText(L"src/c.txt", "gamma");
  action_.SetOptionOnlyNewAndModified(TRUE);

  ASSERT_TRUE(Run());

  EXPECT_EQ("gamma", ReadText(L"dst/c.txt"));
}

TEST_F(ActionSyncTest, CreatesMissingTargetTree) {
  SetPair(L"src", L"new/deep/target");

  ASSERT_TRUE(Run());

  EXPECT_EQ("beta", ReadText(L"new/deep/target/sub/b.txt"));
}

TEST_F(ActionSyncTest, IncompleteFolderPairFails) {
  action_.GetDestinationFolders()->DeleteAll();

  EXPECT_FALSE(action_.HasSingleFolderPair());
  EXPECT_FALSE(Run());
}

TEST_F(ActionSyncTest, SettingsSurviveSaveAndLoad) {
  action_.SetDeleteExtra(FALSE);
  action_.SetReplaceReadOnly(TRUE);
  picojson::object saved;
  ASSERT_TRUE(action_.Save(saved));

  ActionSync loaded;
  ASSERT_TRUE(loaded.Load(saved));

  EXPECT_TRUE(loaded.HasSingleFolderPair());
  EXPECT_FALSE(loaded.GetDeleteExtra());
  EXPECT_TRUE(loaded.GetReplaceReadOnly());
  EXPECT_STREQ(Path(L"src").c_str(), loaded.GetSourceFolders()->GetEntry(0)->GetAlias());
}

TEST_F(ActionSyncTest, CopyRunsAndReportsProgressToOriginal) {
  // Jobs run a copy of the action; the copy writes the last run time back.
  LPENTRY copy = action_.GetNewCopy();
  ASSERT_TRUE(static_cast<ActionSync*>(copy)->StartAction(nullptr));
  delete copy;

  const FILETIME* last = action_.GetTimeOfLastBackUpPtr();
  EXPECT_TRUE(last->dwHighDateTime != 0 || last->dwLowDateTime != 0);
}
