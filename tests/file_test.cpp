#include "stdafx.h"

#include <memory>

#include "test_utils.h"

namespace {
class FileTest : public TempFolderTest {};

FILETIME MakeTime(DWORD64 value) {
  FILETIME time;
  time.dwLowDateTime = DWORD(value);
  time.dwHighDateTime = DWORD(value >> 32);
  return time;
}
}  // namespace

TEST_F(FileTest, GetStatusFillsSizeTimesAndName) {
  WriteText(L"data.bin", "12345");

  WIN32_FIND_DATA status;
  ASSERT_TRUE(CEFile::GetStatus(Path(L"data.bin").c_str(), &status));

  EXPECT_EQ(5u, status.nFileSizeLow);
  EXPECT_EQ(0u, status.nFileSizeHigh);
  EXPECT_STREQ(L"data.bin", status.cFileName);
  EXPECT_TRUE(status.ftLastWriteTime.dwHighDateTime != 0);
  EXPECT_EQ(0u, status.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY);
}

TEST_F(FileTest, GetStatusWorksForDriveRoot) {
  WIN32_FIND_DATA status;
  ASSERT_TRUE(CEFile::GetStatus(Path(L"").substr(0, 3).c_str(), &status));
  EXPECT_NE(0u, status.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY);
}

TEST_F(FileTest, GetStatusFailsForMissingFileAndClearsResult) {
  WIN32_FIND_DATA status;
  memset(&status, 0xCC, sizeof(status));

  EXPECT_FALSE(CEFile::GetStatus(Path(L"missing.txt").c_str(), &status));
  EXPECT_EQ(0u, status.nFileSizeLow);
}

TEST_F(FileTest, IsExist) {
  WriteText(L"here.txt", "x");

  EXPECT_TRUE(CEFile::IsExist(Path(L"here.txt").c_str()));
  EXPECT_TRUE(CEFile::IsExist(root_.c_str()));
  EXPECT_FALSE(CEFile::IsExist(Path(L"gone.txt").c_str()));
}

TEST_F(FileTest, GetLengthOfNamedFile) {
  WriteText(L"len.txt", "abcdefgh");

  DWORD64 size = 0;
  ASSERT_TRUE(CEFile::GetLength(Path(L"len.txt").c_str(), &size));
  EXPECT_EQ(8u, size);
}

TEST_F(FileTest, ReadWriteSeekAndSetLength) {
  CEFile file;
  ASSERT_TRUE(file.Open(Path(L"rw.bin").c_str(), CEFile::eModeReadWrite | CEFile::eModeCreate));
  DWORD done = 0;
  char data[] = "0123456789";
  ASSERT_TRUE(file.Write(data, 10, &done));
  EXPECT_EQ(10u, done);
  EXPECT_EQ(10u, file.GetLength());
  EXPECT_EQ(10u, file.GetPosition());

  ASSERT_TRUE(file.SeekToBegin());
  char buffer[4] = {};
  ASSERT_TRUE(file.Read(buffer, 3, &done));
  EXPECT_STREQ("012", buffer);

  ASSERT_TRUE(file.SetLength(4));
  EXPECT_EQ(4u, file.GetLength());
  file.Close();
  EXPECT_EQ("0123", ReadText(L"rw.bin"));
}

TEST_F(FileTest, OpenFailsForMissingFile) {
  CEFile file;
  EXPECT_FALSE(file.Open(Path(L"missing.bin").c_str(), CEFile::eModeRead));
  EXPECT_FALSE(file.IsValid());
}

TEST_F(FileTest, DuplicateKeepsNameAndOwnsHandle) {
  WriteText(L"dup.txt", "x");
  CEFile file;
  ASSERT_TRUE(file.Open(Path(L"dup.txt").c_str(), CEFile::eModeRead | CEFile::eShareDenyNone));

  std::unique_ptr<CEFile> copy(file.Duplicate());
  ASSERT_NE(nullptr, copy.get());
  EXPECT_TRUE(copy->IsValid());
  EXPECT_NE(file.GetHandle(), copy->GetHandle());
  EXPECT_STREQ(file.GetFileName(), copy->GetFileName());
}

TEST_F(FileTest, DuplicateOfClosedFileReturnsNull) {
  CEFile file;
  std::unique_ptr<CEFile> copy(file.Duplicate());
  EXPECT_EQ(nullptr, copy.get());
}

TEST_F(FileTest, CopyFileAttributesCopiesTimesAndReadOnly) {
  WriteText(L"from.txt", "source");
  WriteText(L"to.txt", "target");
  {
    CEFile from;
    ASSERT_TRUE(from.Open(Path(L"from.txt").c_str(), CEFile::eModeReadWrite));
    FILETIME time = MakeTime(130000000000000000ULL);
    ASSERT_TRUE(from.SetFileTime(&time, &time, &time));
  }
  ASSERT_TRUE(SetFileAttributes(Path(L"from.txt").c_str(), FILE_ATTRIBUTE_READONLY));

  // The source stays open elsewhere: copying attributes must not need it exclusively.
  HANDLE busy = CreateFile(Path(L"from.txt").c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
  ASSERT_NE(INVALID_HANDLE_VALUE, busy);
  const BOOL copied = CEFile::CopyFileAttributes(Path(L"from.txt").c_str(), Path(L"to.txt").c_str());
  CloseHandle(busy);
  ASSERT_TRUE(copied);

  WIN32_FIND_DATA status;
  ASSERT_TRUE(CEFile::GetStatus(Path(L"to.txt").c_str(), &status));
  FILETIME expected = MakeTime(130000000000000000ULL);
  EXPECT_TRUE(CEFile::IsSameFileTime(&status.ftLastWriteTime, &expected));
  EXPECT_NE(0u, status.dwFileAttributes & FILE_ATTRIBUTE_READONLY);
}

TEST_F(FileTest, GetFilesByMaskWithoutMatchesReturnsZero) {
  CStringArray names;
  // The mask is relative to the current folder, which holds the test executable.
  EXPECT_EQ(0, CEFile::GetFilesByMask(&names, L"no_such_folder\\*.none"));
}

TEST_F(FileTest, ApiCopyCopiesContent) {
  WriteText(L"a.txt", "payload");
  ASSERT_TRUE(CEFile::ApiCopy(Path(L"a.txt").c_str(), Path(L"b.txt").c_str()));
  EXPECT_EQ("payload", ReadText(L"b.txt"));
}

TEST(FileStatic, IsSameFileTimeHonoursResolution) {
  FILETIME first = MakeTime(128809273928753750ULL);   // NTFS precision
  FILETIME second = MakeTime(128809273920000000ULL);  // OneDrive, whole seconds

  EXPECT_FALSE(CEFile::IsSameFileTime(&first, &second));
  EXPECT_TRUE(CEFile::IsSameFileTime(&first, &second, 10000000));
  EXPECT_FALSE(CEFile::IsSameFileTime(&first, &second, 0));  // treated as 1, no division by zero
}

TEST(FileStatic, IsDriveName) {
  EXPECT_TRUE(CEFile::IsDriveName(L"C:"));
  EXPECT_TRUE(CEFile::IsDriveName(L"C:\\"));
  EXPECT_FALSE(CEFile::IsDriveName(L"C:\\Windows"));
  EXPECT_TRUE(CEFile::IsDriveName(L"\\\\server\\share"));
  EXPECT_FALSE(CEFile::IsDriveName(L"\\\\server\\share\\folder"));
}

TEST(FileStatic, IsDots) {
  EXPECT_TRUE(CEFile::IsDots(L"."));
  EXPECT_TRUE(CEFile::IsDots(L".."));
  EXPECT_FALSE(CEFile::IsDots(L"...a"));
  EXPECT_FALSE(CEFile::IsDots(L"file"));
}

TEST(FileStatic, ReplaceBadSymbols) {
  CString name(L"a:b/c\\d|e<f>g\"h*i?j");
  CEFile::ReplaceBadSymbols(&name);
  EXPECT_STREQ(L"a-b-c-d-e( f )g'h+i-j", name.GetString());
}
