#include "stdafx.h"

#include "action_7zip.h"
#include "test_utils.h"

namespace {
class Action7zipTest : public TempFolderTest {
 protected:

  void SetUp() override {
    TempFolderTest::SetUp();
    MakeFolder(L"src");
    WriteText(L"src/a.txt", "alpha");
    WriteText(L"src/b.txt", "beta");
    FilesFolder* source = new FilesFolder;
    source->SetAlias(Path(L"src").c_str());
    source->SetSubFolders(TRUE);
    action_.GetSourceFolders()->AddEntry(source);
    action_.SetInfo(L"archive");
  }

  void AddDestination(const std::wstring& relative) {
    FilesFolder* destination = new FilesFolder;
    destination->SetAlias(Path(relative).c_str());
    action_.GetDestinationFolders()->AddEntry(destination);
  }

  // How many entries of an archive have the given file name.
  int CountEntries(const std::wstring& archive, const std::string& name) {
    std::string listing;
    EXPECT_EQ(0u, RunSevenZip(L"l -slt \"" + Path(archive) + L"\"", &listing));
    int count = 0;
    for (size_t at = listing.find("Path = "); at != std::string::npos; at = listing.find("Path = ", at + 1)) {
      const size_t end = listing.find_first_of("\r\n", at);
      const std::string path = listing.substr(at + 7, end - at - 7);
      if (path.size() >= name.size() && path.compare(path.size() - name.size(), name.size(), name) == 0) {
        ++count;
      }
    }
    return count;
  }

  Action7zip action_;
};
}  // namespace

TEST_F(Action7zipTest, ArchivesSourceIntoDestination) {
  AddDestination(L"dst");

  ASSERT_TRUE(action_.StartAction(nullptr));

  EXPECT_EQ(0u, RunSevenZip(L"t \"" + Path(L"dst/archive.7z") + L"\""));
  EXPECT_EQ(1, CountEntries(L"dst/archive.7z", "a.txt"));
  EXPECT_EQ(1, CountEntries(L"dst/archive.7z", "b.txt"));
}

TEST_F(Action7zipTest, EachDestinationGetsEachFileOnce) {
  // One archive object used to be shared by all destinations, so the second
  // archive also contained everything added for the first one.
  AddDestination(L"first");
  AddDestination(L"second");

  ASSERT_TRUE(action_.StartAction(nullptr));

  EXPECT_EQ(1, CountEntries(L"first/archive.7z", "a.txt"));
  EXPECT_EQ(1, CountEntries(L"second/archive.7z", "a.txt"));
  EXPECT_EQ(1, CountEntries(L"second/archive.7z", "b.txt"));
}

TEST_F(Action7zipTest, PercentInArchiveNameDoesNotCrash) {
  // A '%' without a valid conversion used to end the process inside CTime::Format.
  action_.SetInfo(L"backup 100% %Q");
  AddDestination(L"dst");

  ASSERT_TRUE(action_.StartAction(nullptr));

  EXPECT_TRUE(Exists(L"dst/backup 100% %Q.7z"));
}

TEST_F(Action7zipTest, ArchiveNameUsesTimePattern) {
  action_.SetInfo(L"backup %Y");
  AddDestination(L"dst");

  ASSERT_TRUE(action_.StartAction(nullptr));

  EXPECT_TRUE(Exists(L"dst/backup " + std::to_wstring(CTime::GetCurrentTime().GetYear()) + L".7z"));
}

TEST_F(Action7zipTest, UncreatableDestinationFailsAndKeepsLastBackupTime) {
  WriteText(L"blocker", "a file where the destination folder should be");
  AddDestination(L"blocker/dst");

  EXPECT_FALSE(action_.StartAction(nullptr));

  // a failed run must not count as the last backup, or "only new" runs would skip files
  const FILETIME* last = action_.GetTimeOfLastBackUpPtr();
  EXPECT_EQ(0u, last->dwHighDateTime);
  EXPECT_EQ(0u, last->dwLowDateTime);
}

TEST_F(Action7zipTest, FailedDestinationDoesNotStopTheOthers) {
  WriteText(L"blocker", "x");
  AddDestination(L"blocker/dst");
  AddDestination(L"good");

  EXPECT_FALSE(action_.StartAction(nullptr));

  EXPECT_EQ(1, CountEntries(L"good/archive.7z", "a.txt"));
}
