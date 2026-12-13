#include "stdafx.h"
#include <gtest/gtest.h>

#include "helper.h"
#include "language.h"
#include "test_utils.h"

TEST(ConversionApi, StringHelpersPreserveEmptyAndNonemptyInput) {
  EXPECT_TRUE(CEHelper::ASCIItoUNICODE("").IsEmpty());
  EXPECT_STREQ(L"plain ascii 123", CEHelper::ASCIItoUNICODE("plain ascii 123").GetString());
  EXPECT_EQ(0, CEHelper::CountTheSymbols(L"", L'x'));
  EXPECT_EQ(3, CEHelper::CountTheSymbols(L"x\u0416xx", L'x'));
  EXPECT_TRUE(CEFile::IsDriveName(L"E:"));
  EXPECT_TRUE(CEFile::IsDriveName(L"E:\\"));
  EXPECT_FALSE(CEFile::IsDriveName(std::wstring(1024, L'x').c_str()));
}

namespace {
class ConversionFileTest : public TempFolderTest {};
}  // namespace

TEST_F(ConversionFileTest, FileEnumerationCountsIncludeExistingEntries) {
  WriteText(L"one.txt", "one");
  WriteText(L"two.bin", "two");
  const CString previous = CEFile::GetCurrentFolder();
  struct RestoreDirectory {
    CString path;
    ~RestoreDirectory() { SetCurrentDirectoryW(path); }
  } restore{previous};
  ASSERT_TRUE(SetCurrentDirectoryW(root_.c_str()));
  CStringArray names;
  names.Add(L"existing");
  EXPECT_EQ(2, CEFile::GetFilesByMask(&names, L"*.txt", FALSE));
  ASSERT_EQ(2, names.GetSize());
  EXPECT_EQ(L"existing", names[0]);
  EXPECT_EQ(L"one.txt", names[1]);
  EXPECT_EQ(2, CEFile::GetFilesByMask(&names, L"*.missing", FALSE));
  EXPECT_EQ(2, names.GetSize());
}
