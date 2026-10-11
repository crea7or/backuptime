// Document modified at : Wednesday, October 10, 2018 1:06:17 AM , by user : Pavel , from computer : CREA7OR
// Document modified at : Monday, April 26, 2010 2:19:21 AM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include <vector>

#ifndef INVALID_SET_FILE_POINTER
#define INVALID_SET_FILE_POINTER ((DWORD) - 1)
#endif

#ifndef FILE_ATTRIBUTE_RECALL_ON_DATA_ACCESS
#define FILE_ATTRIBUTE_RECALL_ON_DATA_ACCESS 0x400000
#endif

class CEFile {
 public:

  enum OpenFlags {
    eModeRead = 0x0000,
    eModeWrite = 0x0001,
    eModeReadWrite = 0x0002,
    eShareCompat = 0x0000,
    eShareExclusive = 0x0010,
    eShareDenyWrite = 0x0020,
    eShareDenyRead = 0x0030,
    eShareDenyNone = 0x0040,
    eModeNoInherit = 0x0080,
    eModeCreate = 0x1000,
    eModeNoTruncate = 0x2000
  };

  enum SeekPosition { eFileBegin = 0x0, eFileCurrent = 0x1, eFileEnd = 0x2 };

  // Constructors
  CEFile();
  ~CEFile();
  CEFile(HANDLE l_hFile);
  CEFile(LPCWSTR lp_szFileName, DWORD l_dwordOpenFlags, HANDLE l_hTemplate = NULL);

  // Attributes
  explicit operator HANDLE() {
    return m_hFile;
  }

  HANDLE GetHandle() {
    return m_hFile;
  }

  DWORD64 GetPosition();
  BOOL SetPosition(LONGLONG l_longlongNewPos, DWORD l_dwordMethod = FILE_CURRENT, LARGE_INTEGER* lp_stPosResult = NULL);
  BOOL Open(LPCWSTR lp_strFileName, DWORD l_dwordOpenFlags, HANDLE l_hTemplate = NULL);

  BOOL SeekToEnd(LPDWORD lp_dwordSeek = NULL) {
    return Seek(0, eFileEnd, lp_dwordSeek);
  }

  BOOL SeekToBegin() {
    return Seek(0, eFileBegin);
  }

  CEFile* Duplicate();
  BOOL Seek(LONG l_longOffset, DWORD l_dwordFrom, LPDWORD lp_dwordNew = NULL);
  BOOL SetLength(DWORD l_dwordNewLen);
  DWORD64 GetLength();
  BOOL GetStatus(WIN32_FIND_DATA* lp_stStatus);
  BOOL Read(void* lp_voidBufer, DWORD l_dwordCount, LPDWORD lp_dwordRead);
  BOOL Write(const LPVOID lp_voidBuffer, DWORD l_dwordCount, LPDWORD lp_dwordWritten);
  BOOL LockRange(DWORD dwPos, DWORD dwCount);
  BOOL UnlockRange(DWORD dwPos, DWORD dwCount);
  BOOL Flush();
  BOOL Close();
  BOOL IsValid();

  LPCWSTR GetFileName() {
    return m_csFileName;
  };

  BOOL SetFileAttributes(DWORD l_dwordAttr);
  DWORD GetFileAttributes();

  BOOL GetFileTime(LPFILETIME lpCreationTime, LPFILETIME lpLastAccessTime, LPFILETIME lpLastWriteTime);
  BOOL SetFileTime(LPFILETIME lpCreationTime, LPFILETIME lpLastAccessTime, LPFILETIME lpLastWriteTime);

  // Static Operatiors
  static BOOL CopyFileAttributes(LPCWSTR lp_strFileFrom, LPCWSTR lp_strFileTo);
  static BOOL CopyFileAttributes(CEFile* lp_strFileFrom, CEFile* lp_strFileTo);
  static BOOL CopyFolderAttributes(LPCWSTR lp_strFileFrom, LPCWSTR lp_strFileTo);
  static BOOL ShellCopy(LPCWSTR lp_strFileFrom, LPCWSTR lp_strFileTo);
  static BOOL ApiCopy(LPCWSTR lp_strFileFrom, LPCWSTR lp_strFileTo);
  static BOOL IsSameFileTime(FILETIME* lp_strFileFirst, FILETIME* lp_strFileSecond, DWORD l_dwordResolution = 1);
  static BOOL IsAccessible(LPCWSTR lp_strFilename);
  static BOOL SetFileAttributes(LPCWSTR lp_strName, DWORD l_dwordAttr);
  static DWORD GetFileAttributes(LPCWSTR lp_strName);
  static BOOL Rename(LPCWSTR lpszOldName, LPCWSTR lpszNewName);
  static BOOL GetCurrentFolder(CString* lp_csStrign);
  static CString GetCurrentFolder();
  static int GetFilesByMask(std::vector<CString>* lp_csaNames, LPCWSTR lp_strPath, BOOL l_boolFolders = FALSE);
  static BOOL Remove(LPCWSTR lp_strFileName);
  static BOOL RemoveFolder(LPCWSTR lpszFolderName);
  static BOOL GetStatus(LPCWSTR lp_strFileName, WIN32_FIND_DATA* lp_stStatus);
  static BOOL GetLength(LPCWSTR lp_strFileName, LPDWORD lp_dwordSize);
  static BOOL GetLength(LPCWSTR lp_strFileName, DWORD64* lp_dword64Size);
  static BOOL IsExist(LPCWSTR lp_strName);
  static BOOL DeleteExist(LPCWSTR lp_strName);
  static BOOL IsDriveName(LPCWSTR lp_strName);
  static BOOL CreateFolder(LPCWSTR lp_strName);
  static BOOL PickTheFolder(CWnd* mfcWndPtr, CString* lp_csFolder);
  static BOOL PickTheFile(CWnd* mfcWndPtr, CString* lp_csFolder, LPCWSTR lp_strMask);
  static void ReplaceBadSymbols(LPSTRING lp_csString);
  static BOOL IsDots(LPCWSTR lp_strName);

  struct OPENFILENAMEEX : public OPENFILENAME {
    void* pvReserved;
    DWORD dwReserved;
    DWORD FlagsEx;
  };

 protected:

  HANDLE m_hFile;
  CString m_csFileName;
  BOOL m_boolCloseOnDelete;
};

typedef CEFile* LPFILE;
