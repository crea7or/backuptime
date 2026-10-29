#include "stdafx.h"

#include "action_7zip.h"
#include "action_copy.h"
#include "action_sync.h"
#include "gitignore.h"
#include "test_utils.h"

namespace {
GitIgnore Rules(const std::string& text, const std::wstring& directory = L"") {
  GitIgnore rules;
  EXPECT_TRUE(rules.AddRules(directory, text));
  return rules;
}

bool IgnoredFile(const GitIgnore& rules, const wchar_t* path) {
  return rules.IsIgnored(path, false);
}

bool IgnoredFolder(const GitIgnore& rules, const wchar_t* path) {
  return rules.IsIgnored(path, true);
}
}  // namespace

TEST(GitIgnore, NamesMatchAtAnyDepth) {
  GitIgnore rules = Rules("*.obj\nThumbs.db\n");
  EXPECT_TRUE(IgnoredFile(rules, L"a.obj"));
  EXPECT_TRUE(IgnoredFile(rules, L"src/deep/b.OBJ"));  // case is ignored, as on Windows
  EXPECT_TRUE(IgnoredFile(rules, L"x\\thumbs.db"));
  EXPECT_FALSE(IgnoredFile(rules, L"a.obj.txt"));
  EXPECT_FALSE(IgnoredFile(rules, L"obj"));
}

TEST(GitIgnore, CommentsBlankLinesAndEscapes) {
  GitIgnore rules = Rules("# comment\n\n\\#hash\n\\!bang\ntrailing   \nkeep\\ \r\n");
  EXPECT_FALSE(IgnoredFile(rules, L"# comment"));
  EXPECT_TRUE(IgnoredFile(rules, L"#hash"));
  EXPECT_TRUE(IgnoredFile(rules, L"!bang"));
  EXPECT_TRUE(IgnoredFile(rules, L"trailing"));
  EXPECT_TRUE(IgnoredFile(rules, L"keep "));
}

TEST(GitIgnore, FolderOnlyRules) {
  GitIgnore rules = Rules("build/\n");
  EXPECT_TRUE(IgnoredFolder(rules, L"build"));
  EXPECT_FALSE(IgnoredFile(rules, L"build"));
  EXPECT_TRUE(IgnoredFile(rules, L"build/out.exe"));  // through the ignored folder
  EXPECT_TRUE(IgnoredFile(rules, L"src/build/x"));
}

TEST(GitIgnore, AnchoredRules) {
  GitIgnore rules = Rules("/root.txt\ndoc/*.tmp\n");
  EXPECT_TRUE(IgnoredFile(rules, L"root.txt"));
  EXPECT_FALSE(IgnoredFile(rules, L"sub/root.txt"));
  EXPECT_TRUE(IgnoredFile(rules, L"doc/a.tmp"));
  EXPECT_FALSE(IgnoredFile(rules, L"doc/sub/a.tmp"));  // '*' stays within one name
  EXPECT_FALSE(IgnoredFile(rules, L"other/doc/a.tmp"));
}

TEST(GitIgnore, DoubleStar) {
  GitIgnore rules = Rules("**/logs\na/**/b\nout/**\n");
  EXPECT_TRUE(IgnoredFolder(rules, L"logs"));
  EXPECT_TRUE(IgnoredFolder(rules, L"x/y/logs"));
  EXPECT_TRUE(IgnoredFile(rules, L"a/b"));
  EXPECT_TRUE(IgnoredFile(rules, L"a/x/y/b"));
  EXPECT_FALSE(IgnoredFile(rules, L"a/xb"));
  EXPECT_TRUE(IgnoredFile(rules, L"out/x/y"));
  EXPECT_FALSE(IgnoredFolder(rules, L"out"));  // "out/**" matches what is inside only
}

TEST(GitIgnore, QuestionMarkAndClasses) {
  GitIgnore rules = Rules("file?.txt\n[abc]x\n[!0-9]y\n[[:digit:]]z\n");
  EXPECT_TRUE(IgnoredFile(rules, L"file1.txt"));
  EXPECT_FALSE(IgnoredFile(rules, L"file12.txt"));
  EXPECT_TRUE(IgnoredFile(rules, L"Bx"));
  EXPECT_FALSE(IgnoredFile(rules, L"dx"));
  EXPECT_TRUE(IgnoredFile(rules, L"ay"));
  EXPECT_FALSE(IgnoredFile(rules, L"5y"));
  EXPECT_TRUE(IgnoredFile(rules, L"7z"));
  EXPECT_FALSE(IgnoredFile(rules, L"az"));
}

TEST(GitIgnore, NegationAndOrder) {
  GitIgnore rules = Rules("*.log\n!keep.log\n");
  EXPECT_TRUE(IgnoredFile(rules, L"a.log"));
  EXPECT_FALSE(IgnoredFile(rules, L"keep.log"));

  GitIgnore reversed = Rules("!keep.log\n*.log\n");  // the last matching rule wins
  EXPECT_TRUE(IgnoredFile(reversed, L"keep.log"));
}

TEST(GitIgnore, NegationCannotReviveInsideIgnoredFolder) {
  GitIgnore rules = Rules("cache/\n!cache/keep.txt\n");
  EXPECT_TRUE(IgnoredFile(rules, L"cache/keep.txt"));
}

TEST(GitIgnore, NestedFilesApplyBelowTheirFolder) {
  GitIgnore rules = Rules("*.tmp\n");
  ASSERT_TRUE(rules.AddRules(L"sub", "!important.tmp\n/local.txt\n"));
  EXPECT_TRUE(IgnoredFile(rules, L"x.tmp"));
  EXPECT_FALSE(IgnoredFile(rules, L"sub/important.tmp"));  // deeper file wins
  EXPECT_TRUE(IgnoredFile(rules, L"important.tmp"));       // outside sub/ the root rule applies
  EXPECT_TRUE(IgnoredFile(rules, L"sub/local.txt"));
  EXPECT_FALSE(IgnoredFile(rules, L"sub/deeper/local.txt"));
  EXPECT_FALSE(IgnoredFile(rules, L"local.txt"));
}

TEST(GitIgnore, MalformedPatternsMatchNothing) {
  GitIgnore rules = Rules("[abc\ntrailing\\\n[[:nonsense:]]\nok\n");
  EXPECT_FALSE(IgnoredFile(rules, L"[abc"));
  EXPECT_FALSE(IgnoredFile(rules, L"a"));
  EXPECT_TRUE(IgnoredFile(rules, L"ok"));  // the other rules still work
}

TEST(GitIgnore, RejectsInvalidText) {
  GitIgnore rules;
  EXPECT_FALSE(rules.AddRules(L"", std::string("bad \xC3\x28 utf8\n")));
  EXPECT_FALSE(rules.AddRules(L"", std::string("nul\0inside", 10)));
  EXPECT_TRUE(rules.AddRules(L"", "\xEF\xBB\xBF" "with_bom\n"));
  EXPECT_TRUE(IgnoredFile(rules, L"with_bom"));
}

TEST(GitIgnore, LargeRuleSetsAndDeepPathsStayCorrect) {
  // Master's matcher shared one work budget across all rules and path levels and
  // failed the backup once it ran out on large .gitignore files.
  std::string text;
  for (int i = 0; i < 3000; ++i) {
    text += "**/generated_" + std::to_string(i) + "/**/*.[ch]pp\n";
  }
  text += "*.secret\n";
  GitIgnore rules = Rules(text);
  std::wstring deep;
  for (int i = 0; i < 60; ++i) {
    deep += L"level" + std::to_wstring(i) + L"/";
  }
  const DWORD started = GetTickCount();
  EXPECT_TRUE(IgnoredFile(rules, (deep + L"x.secret").c_str()));
  EXPECT_FALSE(IgnoredFile(rules, (deep + L"x.cpp").c_str()));
  EXPECT_TRUE(IgnoredFile(rules, (L"generated_2999/" + deep + L"x.hpp").c_str()));
  EXPECT_LT(GetTickCount() - started, 5000u);
}

TEST(GitIgnore, RelativePath) {
  std::wstring relative;
  ASSERT_TRUE(GitIgnore::RelativePath(L"C:\\Data\\", L"c:\\data\\Sub\\A.txt", &relative));
  EXPECT_EQ(L"Sub\\A.txt", relative);
  ASSERT_TRUE(GitIgnore::RelativePath(L"C:\\Data", L"C:\\Data", &relative));
  EXPECT_EQ(L"", relative);
  EXPECT_FALSE(GitIgnore::RelativePath(L"C:\\Data", L"C:\\DataX\\a", &relative));
}

namespace {
class GitIgnoreActionsTest : public TempFolderTest {
 protected:

  void SetUp() override {
    TempFolderTest::SetUp();
    MakeFolder(L"src");
    MakeFolder(L"src/build");
    MakeFolder(L"src/lib");
    WriteText(L"src/.gitignore", "build/\n*.log\n");
    WriteText(L"src/lib/.gitignore", "!keep.log\n");
    WriteText(L"src/main.cpp", "main");
    WriteText(L"src/debug.log", "noise");
    WriteText(L"src/build/app.exe", "binary");
    WriteText(L"src/lib/keep.log", "kept");
    WriteText(L"src/lib/other.log", "noise");
  }

  FilesFolder* Source(bool respect) {
    FilesFolder* folder = new FilesFolder;
    folder->SetAlias(Path(L"src").c_str());
    folder->SetSubFolders(TRUE);
    folder->SetContent(TRUE);
    folder->GetFilters()->SetRespectGitIgnore(respect);
    return folder;
  }

  FilesFolder* Target(const std::wstring& relative) {
    FilesFolder* folder = new FilesFolder;
    folder->SetAlias(Path(relative).c_str());
    return folder;
  }
};
}  // namespace

TEST_F(GitIgnoreActionsTest, CopyLeavesOutIgnoredFiles) {
  ActionCopy action;
  action.GetSourceFolders()->AddEntry(Source(true));
  action.GetDestinationFolders()->AddEntry(Target(L"dst"));

  ASSERT_TRUE(action.StartAction(nullptr)) << CStringA(LastMessage()).GetString();

  EXPECT_EQ("main", ReadText(L"dst/main.cpp"));
  EXPECT_EQ("kept", ReadText(L"dst/lib/keep.log"));
  EXPECT_TRUE(Exists(L"dst/.gitignore"));
  EXPECT_FALSE(Exists(L"dst/debug.log"));
  EXPECT_FALSE(Exists(L"dst/lib/other.log"));
  EXPECT_FALSE(Exists(L"dst/build"));
}

TEST_F(GitIgnoreActionsTest, OptionOffCopiesEverything) {
  ActionCopy action;
  action.GetSourceFolders()->AddEntry(Source(false));
  action.GetDestinationFolders()->AddEntry(Target(L"dst"));

  ASSERT_TRUE(action.StartAction(nullptr));

  EXPECT_TRUE(Exists(L"dst/debug.log"));
  EXPECT_TRUE(Exists(L"dst/build/app.exe"));
}

TEST_F(GitIgnoreActionsTest, UnreadableRulesStopTheCopy) {
  // Copying without all rules could publish files the user wanted left out.
  HANDLE locked = CreateFile(Path(L"src/lib/.gitignore").c_str(), GENERIC_READ, 0, nullptr, OPEN_EXISTING, 0, nullptr);
  ASSERT_NE(INVALID_HANDLE_VALUE, locked);
  ActionCopy action;
  action.GetSourceFolders()->AddEntry(Source(true));
  action.GetDestinationFolders()->AddEntry(Target(L"dst"));

  const BOOL result = action.StartAction(nullptr);
  CloseHandle(locked);

  EXPECT_FALSE(result);
  EXPECT_FALSE(Exists(L"dst/lib/other.log"));
  EXPECT_FALSE(Exists(L"dst/main.cpp"));
}

TEST_F(GitIgnoreActionsTest, RulesFilesStayEditableDuringBackup) {
  // Master kept .gitignore files open without write sharing for the whole run.
  GitIgnore rules;
  std::wstring error;
  ASSERT_TRUE(rules.LoadDirectory(Path(L"src"), L"", &error));
  HANDLE edit = CreateFile(Path(L"src/.gitignore").c_str(), GENERIC_WRITE, 0, nullptr, OPEN_EXISTING, 0, nullptr);
  EXPECT_NE(INVALID_HANDLE_VALUE, edit);
  CloseHandle(edit);
}

TEST_F(GitIgnoreActionsTest, ArchiveLeavesOutIgnoredFiles) {
  Action7zip action;
  action.GetSourceFolders()->AddEntry(Source(true));
  action.GetDestinationFolders()->AddEntry(Target(L"dst"));
  action.SetInfo(L"archive");

  ASSERT_TRUE(action.StartAction(nullptr));

  std::string listing;
  ASSERT_EQ(0u, RunSevenZip(L"l \"" + Path(L"dst/archive.7z") + L"\"", &listing));
  EXPECT_NE(std::string::npos, listing.find("main.cpp"));
  EXPECT_NE(std::string::npos, listing.find("keep.log"));
  EXPECT_EQ(std::string::npos, listing.find("debug.log"));
  EXPECT_EQ(std::string::npos, listing.find("app.exe"));
}

TEST_F(GitIgnoreActionsTest, SyncKeepsIgnoredTargetItems) {
  MakeFolder(L"dst");
  MakeFolder(L"dst/build");
  WriteText(L"dst/build/local.bin", "built in target");
  WriteText(L"dst/target.log", "target log");
  WriteText(L"dst/stale.txt", "stale");
  ActionSync action;
  action.GetSourceFolders()->AddEntry(Source(true));
  action.GetDestinationFolders()->AddEntry(Target(L"dst"));
  action.SetOptionOnlyNewAndModified(FALSE);

  ASSERT_TRUE(action.StartAction(nullptr)) << CStringA(LastMessage()).GetString();

  EXPECT_EQ("main", ReadText(L"dst/main.cpp"));
  EXPECT_EQ("kept", ReadText(L"dst/lib/keep.log"));
  EXPECT_FALSE(Exists(L"dst/debug.log"));
  EXPECT_FALSE(Exists(L"dst/stale.txt"));                         // normal extra: deleted
  EXPECT_EQ("built in target", ReadText(L"dst/build/local.bin"));  // ignored: kept
  EXPECT_EQ("target log", ReadText(L"dst/target.log"));
}

TEST(GitIgnoreOption, SavedWithFolderAndCopied) {
  FilesFolder folder;
  folder.GetFilters()->SetRespectGitIgnore(true);
  picojson::object saved;
  folder.Save(saved);
  FilesFolder loaded;
  ASSERT_TRUE(loaded.Load(saved));
  EXPECT_TRUE(loaded.GetFilters()->GetRespectGitIgnore());

  FilesFolder* copy = static_cast<FilesFolder*>(folder.GetNewCopy());
  EXPECT_TRUE(copy->GetFilters()->GetRespectGitIgnore());
  delete copy;

  FilesFolder old_format;
  picojson::object without;
  EXPECT_TRUE(old_format.Load(without));
  EXPECT_FALSE(old_format.GetFilters()->GetRespectGitIgnore());
}
