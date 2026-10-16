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
  CEFile(HANDLE file_handle);
  CEFile(LPCWSTR file_name, DWORD open_flags, HANDLE template_file = NULL);

  // Attributes
  explicit operator HANDLE() {
    return file_handle_;
  }

  HANDLE GetHandle() {
    return file_handle_;
  }

  DWORD64 GetPosition();
  BOOL SetPosition(LONGLONG new_pos, DWORD method = FILE_CURRENT, LARGE_INTEGER* pos_result = NULL);
  BOOL Open(LPCWSTR file_name, DWORD open_flags, HANDLE template_file = NULL);

  BOOL SeekToEnd(LPDWORD seek = NULL) {
    return Seek(0, eFileEnd, seek);
  }

  BOOL SeekToBegin() {
    return Seek(0, eFileBegin);
  }

  CEFile* Duplicate();
  BOOL Seek(LONG offset, DWORD from, LPDWORD position_output = NULL);
  BOOL SetLength(DWORD new_length);
  DWORD64 GetLength();
  BOOL GetStatus(WIN32_FIND_DATA* status);
  BOOL Read(void* buffer, DWORD count, LPDWORD bytes_read);
  BOOL Write(const LPVOID buffer, DWORD count, LPDWORD bytes_written);
  BOOL LockRange(DWORD dw_pos, DWORD dw_count);
  BOOL UnlockRange(DWORD dw_pos, DWORD dw_count);
  BOOL Flush();
  BOOL Close();
  BOOL IsValid();

  LPCWSTR GetFileName() {
    return file_name_;
  };

  BOOL SetFileAttributes(DWORD attr);
  DWORD GetFileAttributes();

  BOOL GetFileTime(LPFILETIME lp_creation_time, LPFILETIME lp_last_access_time, LPFILETIME lp_last_write_time);
  BOOL SetFileTime(LPFILETIME lp_creation_time, LPFILETIME lp_last_access_time, LPFILETIME lp_last_write_time);

  // Static Operatiors
  static BOOL CopyFileAttributes(LPCWSTR source_path, LPCWSTR target_path);
  static BOOL CopyFileAttributes(CEFile* source_path, CEFile* target_path);
  static BOOL CopyFolderAttributes(LPCWSTR source_path, LPCWSTR target_path);
  static BOOL ShellCopy(LPCWSTR source_path, LPCWSTR target_path);
  static BOOL ApiCopy(LPCWSTR source_path, LPCWSTR target_path);
  static BOOL IsSameFileTime(FILETIME* first_time, FILETIME* second_time, DWORD resolution = 1);
  static BOOL IsAccessible(LPCWSTR filename);
  static BOOL SetFileAttributes(LPCWSTR name, DWORD attr);
  static DWORD GetFileAttributes(LPCWSTR name);
  static BOOL Rename(LPCWSTR lpsz_old_name, LPCWSTR lpsz_new_name);
  static BOOL GetCurrentFolder(CString* folder_output);
  static CString GetCurrentFolder();
  static int GetFilesByMask(std::vector<CString>* names, LPCWSTR path, BOOL folders = FALSE);
  static BOOL Remove(LPCWSTR file_name);
  static BOOL RemoveFolder(LPCWSTR lpsz_folder_name);
  static BOOL GetStatus(LPCWSTR file_name, WIN32_FIND_DATA* status);
  static BOOL GetLength(LPCWSTR file_name, LPDWORD size);
  static BOOL GetLength(LPCWSTR file_name, DWORD64* size);
  static BOOL IsExist(LPCWSTR name);
  static BOOL DeleteExist(LPCWSTR name);
  static BOOL IsDriveName(LPCWSTR name);
  static BOOL CreateFolder(LPCWSTR name);
  static BOOL PickTheFolder(CWnd* mfc_wnd, CString* folder);
  static BOOL PickTheFile(CWnd* mfc_wnd, CString* folder, LPCWSTR mask);
  static void ReplaceBadSymbols(StringPointer text_output);
  static BOOL IsDots(LPCWSTR name);

  struct OPENFILENAMEEX : public OPENFILENAME {
    void* pvReserved;
    DWORD dwReserved;
    DWORD FlagsEx;
  };

 protected:

  HANDLE file_handle_;
  CString file_name_;
  BOOL close_on_delete_;
};

using CEFilePointer = CEFile*;
