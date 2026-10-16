// Document modified at : Wednesday, October 10, 2018 1:05:13 AM , by user : Pavel , from computer : CREA7OR
// Document modified at : Wednesday, July 09, 2014 7:08:43 PM , by user : Pavel Sokolov , from computer : XPDEVELOPMENT
#include "stdafx.h"

#include "CEFile.h"

#include <shlobj.h>

#include <vector>

#include "aclapi.h"
#include "engine/native_helpers.h"
#include "item.h"
#include "size_utils.h"

CEFile::CEFile() {
  file_handle_ = INVALID_HANDLE_VALUE;
  close_on_delete_ = TRUE;
}

CEFile::CEFile(HANDLE file_handle) {
  file_handle_ = file_handle;
  close_on_delete_ = TRUE;
}

CEFile::CEFile(LPCWSTR file_name, DWORD open_flags, HANDLE template_file) {
  file_handle_ = INVALID_HANDLE_VALUE;
  close_on_delete_ = TRUE;
  Open(file_name, open_flags, template_file);
}

CEFile::~CEFile() {
  if (file_handle_ != INVALID_HANDLE_VALUE && close_on_delete_) {
    Close();
  }
}

CEFile* CEFile::Duplicate() {
  CEFile* file = new CEFile(INVALID_HANDLE_VALUE);
  HANDLE file_handle;
  if (::DuplicateHandle(::GetCurrentProcess(), file_handle_, ::GetCurrentProcess(), &file_handle, 0, FALSE, DUPLICATE_SAME_ACCESS)) {
    file->file_handle_ = file_handle;
    file->close_on_delete_ = close_on_delete_;
  } else {
    delete file;
    CEFileError error(GetFileName());
  }
  return file;
}

BOOL CEFile::Open(LPCWSTR file_name, DWORD open_flags, HANDLE template_file) {
  BOOL result = FALSE;

  if (file_handle_ != INVALID_HANDLE_VALUE && close_on_delete_) {
    Close();
  }
  file_handle_ = INVALID_HANDLE_VALUE;
  file_name_.Empty();
  file_name_ = file_name;
  // map read/write mode
  DWORD access = 0;
  switch (open_flags & 3) {
    case eModeRead:
      access = GENERIC_READ;
      break;
    case eModeWrite:
      access = GENERIC_WRITE;
      break;
    case eModeReadWrite:
      access = GENERIC_READ | GENERIC_WRITE;
      break;
    default:
      ASSERT(FALSE);  // invalid share mode
  }

  // map share mode
  DWORD share_mode = 0;
  switch (open_flags & 0x70)  // map compatibility mode to exclusive
  {
    case eShareCompat:
    case eShareExclusive:
      share_mode = 0;
      break;
    case eShareDenyWrite:
      share_mode = FILE_SHARE_READ;
      break;
    case eShareDenyRead:
      share_mode = FILE_SHARE_WRITE;
      break;
    case eShareDenyNone:
      share_mode = FILE_SHARE_WRITE | FILE_SHARE_READ | FILE_SHARE_DELETE;
      break;
    default:
      ASSERT(FALSE);  // invalid share mode?
  }

  // map modeNoInherit flag
  SECURITY_ATTRIBUTES attr;
  attr.nLength = sizeof(attr);
  attr.lpSecurityDescriptor = NULL;
  attr.bInheritHandle = (open_flags & eModeNoInherit) == 0;

  // map creation flags
  DWORD create_flag;
  if (open_flags & eModeCreate) {
    if (open_flags & eModeNoTruncate) {
      create_flag = OPEN_ALWAYS;
    } else {
      create_flag = CREATE_ALWAYS;
    }
  } else {
    create_flag = OPEN_EXISTING;
  }
  // attempt file creation
  HANDLE file_handle = ::CreateFile(LPCWSTR(file_name_), access, share_mode, &attr, create_flag, FILE_ATTRIBUTE_NORMAL, template_file);
  if (file_handle != INVALID_HANDLE_VALUE) {
    file_handle_ = file_handle;
    close_on_delete_ = TRUE;
    result = TRUE;
  } else {
    CEFileError error(GetFileName());
  }
  return result;
}

BOOL CEFile::Read(void* buffer, DWORD count, LPDWORD bytes_read) {
  BOOL result = FALSE;
  if (count == 0) {
    *bytes_read = 0;
    return TRUE;
  }
  if (::ReadFile(file_handle_, buffer, count, bytes_read, NULL)) {
    result = TRUE;
  } else {
    CEFileError error(GetFileName());
  }
  return result;
}

BOOL CEFile::Write(const LPVOID buffer, DWORD count, LPDWORD bytes_written) {
  BOOL result = FALSE;
  if (count == 0) {
    *bytes_written = 0;
    return TRUE;
  }
  if (::WriteFile(file_handle_, buffer, count, bytes_written, NULL)) {
    result = TRUE;
  } else {
    CEFileError error(GetFileName());
  }
  return result;
}

BOOL CEFile::Seek(LONG offset, DWORD from, LPDWORD position_output) {
  BOOL result = FALSE;
  DWORD new_position = ::SetFilePointer(file_handle_, offset, NULL, from);
  if (new_position != INVALID_SET_FILE_POINTER) {
    result = TRUE;
    if (position_output != NULL) {
      *position_output = new_position;
    }
  } else {
    CEFileError error(GetFileName());
  }
  return result;
}

DWORD64 CEFile::GetPosition() {
  DWORD64 byte_offset = 0;
  LARGE_INTEGER position_result;
  if (SetPosition(0, FILE_CURRENT, &position_result)) {
    byte_offset = position_result.QuadPart;
  }
  return byte_offset;
}

BOOL CEFile::SetPosition(LONGLONG new_pos, DWORD method, LARGE_INTEGER* pos_result) {
  BOOL result = FALSE;
  DWORD64 byte_offset = 0;
  LARGE_INTEGER position_result, position_offset;
  position_offset.QuadPart = new_pos;
  result = ::SetFilePointerEx(file_handle_, position_offset, &position_result, method);
  if (result == FALSE) {
    CEFileError error(GetFileName());
  } else {
    byte_offset = position_result.QuadPart;
  }
  if (pos_result != NULL) {
    pos_result->QuadPart = position_result.QuadPart;
  }
  return result;
}

BOOL CEFile::Flush() {
  BOOL result = FALSE;
  if (::FlushFileBuffers(file_handle_)) {
    result = TRUE;
  } else {
    CEFileError error(GetFileName());
  }
  return result;
}

BOOL CEFile::Close() {
  BOOL result = TRUE;
  if (file_handle_ != INVALID_HANDLE_VALUE) {
    if (!::CloseHandle(file_handle_)) {
      CEFileError error(GetFileName());
      result = FALSE;
    }
    file_handle_ = INVALID_HANDLE_VALUE;
    close_on_delete_ = FALSE;
    file_name_.Empty();
  }
  return result;
}

DWORD64 CEFile::GetLength() {
  DWORD64 file_size = 0;
  DWORD size_high, size_low;
  size_low = ::GetFileSize(file_handle_, &size_high);
  // If we failed ...
  if (size_low == INVALID_FILE_SIZE && (GetLastError()) != NO_ERROR) {
    CEFileError error(GetFileName());
  }
  // End of error handler.
  else {
    file_size = CEHelper::MakeDword64(size_low, size_high);
  }
  return file_size;
}

BOOL CEFile::GetLength(LPCWSTR file_name, DWORD64* size) {
  BOOL result = TRUE;
  WIN32_FIND_DATA to_file;
  memset(&to_file, 0, sizeof(WIN32_FIND_DATA));
  if (CEFile::GetStatus(file_name, &to_file)) {
    *size = to_file.nFileSizeLow | (DWORD64(to_file.nFileSizeHigh) << 32);
  } else {
    result = FALSE;
  }
  return result;
}

BOOL CEFile::IsValid() {
  if (file_handle_ != INVALID_HANDLE_VALUE) {
    return TRUE;
  } else {
    return FALSE;
  }
}

BOOL CEFile::CreateFolder(LPCWSTR name) {
  if (!name || !*name) {
    SetLastError(ERROR_INVALID_NAME);
    return FALSE;
  }
  if (_tcslen(name) >= MAX_PATH) {
    SetLastError(ERROR_FILENAME_EXCED_RANGE);
    return FALSE;
  }
  if (CreateDirectory(name, NULL) == FALSE) {
    const DWORD error = GetLastError();
    if (error == ERROR_ALREADY_EXISTS) {
      const DWORD attributes = ::GetFileAttributes(name);
      return attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_DIRECTORY);
    }
    if (error == ERROR_PATH_NOT_FOUND) {
      CString parent(name);
      const int slash = parent.ReverseFind(L'\\');
      if (slash > 0 && !CEFile::IsDriveName(name)) {
        parent = parent.Left(slash + (slash == 2 ? 1 : 0));
        if (CreateFolder(parent)) {
          return CreateDirectory(name, nullptr);
        }
      }
    }
    SetLastError(error);
    return FALSE;
  }
  return TRUE;
}

BOOL CEFile::SetFileAttributes(LPCWSTR name, DWORD attr) {
  BOOL result;
  result = ::SetFileAttributes(name, attr);
  if (!result) {
    CEFileError error(name);
  } else {
    if ((attr & FILE_ATTRIBUTE_ENCRYPTED) > 0) {
      result = EncryptFile(name);
      if (!result) {
        CEFileError error(name);
      }
    }
  }
  return result;
}

BOOL CEFile::SetFileAttributes(DWORD attr) {
  return SetFileAttributes(file_name_, attr);
}

DWORD CEFile::GetFileAttributes(LPCWSTR name) {
  DWORD attr = 0;
  attr = ::GetFileAttributes(name);
  if (attr == INVALID_FILE_ATTRIBUTES) {
    CEFileError error(name);
  }
  return attr;
}

DWORD CEFile::GetFileAttributes() {
  return GetFileAttributes(file_name_);
}

BOOL CEFile::GetFileTime(LPFILETIME lp_creation_time, LPFILETIME lp_last_access_time, LPFILETIME lp_last_write_time) {
  BOOL result;
  result = ::GetFileTime(file_handle_, lp_creation_time, lp_last_access_time, lp_last_write_time);
  if (!result) {
    CEFileError error(GetFileName());
  }
  return result;
}

BOOL CEFile::SetFileTime(LPFILETIME lp_creation_time, LPFILETIME lp_last_access_time, LPFILETIME lp_last_write_time) {
  BOOL result;
  result = ::SetFileTime(file_handle_, lp_creation_time, lp_last_access_time, lp_last_write_time);
  if (!result) {
    CEFileError error(GetFileName());
  }
  return result;
}

BOOL CEFile::GetStatus(WIN32_FIND_DATA* status) {
  return GetStatus(file_name_, status);
}

BOOL CEFile::GetStatus(LPCWSTR file_name, WIN32_FIND_DATA* status) {
  return backup::engine::Status(file_name, status) ? TRUE : FALSE;
}

BOOL CEFile::CopyFileAttributes(LPCWSTR source_path, LPCWSTR target_path) {
  BOOL result = FALSE;

  CEFile source_file, target_file;
  if (source_file.Open(source_path, CEFile::eModeRead)) {
    if (target_file.Open(target_path, CEFile::eModeReadWrite | CEFile::eShareDenyWrite | CEFile::eModeNoTruncate)) {
      result = CopyFileAttributes(&source_file, &target_file);
      target_file.Close();
    }
    source_file.Close();
  }

  return result;
}

BOOL CEFile::CopyFileAttributes(CEFile* source_file, CEFile* target_file) {
  BOOL result = FALSE;
  DWORD to_file_attr;
  WIN32_FIND_DATA from_file;
  if (source_file->GetStatus(&from_file)) {
    to_file_attr = target_file->GetFileAttributes();
    if ((to_file_attr & FILE_ATTRIBUTE_READONLY) > 0) {
      to_file_attr &= ~FILE_ATTRIBUTE_READONLY;
      target_file->SetFileAttributes(to_file_attr);
    }
    if (::SetFileTime(target_file->GetHandle(), &from_file.ftCreationTime, &from_file.ftLastAccessTime, &from_file.ftLastWriteTime)) {
      if (target_file->SetFileAttributes(from_file.dwFileAttributes)) {
        result = TRUE;
      }
    } else {
      CEFileError error(target_file->GetFileName());
    }
  }
  return result;
}

BOOL CEFile::CopyFolderAttributes(LPCWSTR source_path, LPCWSTR target_path) {
  BOOL result = FALSE;
  DWORD to_file_attr;
  to_file_attr = GetFileAttributes(source_path);
  if (to_file_attr != INVALID_FILE_ATTRIBUTES) {
    if (SetFileAttributes(target_path, to_file_attr)) {
      result = TRUE;
    } else {
      CEFileError error(target_path);
    }
  } else {
    CEFileError error(source_path);
  }
  return result;
}

BOOL CEFile::ShellCopy(LPCWSTR from, LPCWSTR to) {
  if (from == nullptr || to == nullptr) {
    return FALSE;
  }
  std::vector<wchar_t> source(from, from + _tcslen(from));
  source.push_back(L'\0');
  source.push_back(L'\0');
  std::vector<wchar_t> destination(to, to + _tcslen(to));
  destination.push_back(L'\0');
  destination.push_back(L'\0');
  SHFILEOPSTRUCT operation = {};
  operation.wFunc = FO_COPY;
  operation.pFrom = source.data();
  operation.pTo = destination.data();
  operation.fFlags = FOF_SILENT | FOF_NOCONFIRMATION | FOF_NOERRORUI | FOF_NOCONFIRMMKDIR;
  return SHFileOperation(&operation) == 0 && !operation.fAnyOperationsAborted;
}

BOOL CEFile::IsAccessible(LPCWSTR filename) {
  return ::GetFileAttributes(filename) != INVALID_FILE_ATTRIBUTES;
}

BOOL CEFile::ApiCopy(LPCWSTR source_path, LPCWSTR target_path) {
  return CopyFileEx(source_path, target_path, NULL, NULL, NULL, COPY_FILE_ALLOW_DECRYPTED_DESTINATION | 0x00000800);
}

BOOL CEFile::IsSameFileTime(FILETIME* first_time, FILETIME* second_time, DWORD resolution) {
  DWORD64 first_time_value = (first_time->dwLowDateTime | (DWORD64(first_time->dwHighDateTime) << 32)) / resolution;
  DWORD64 second_time_value = (second_time->dwLowDateTime | (DWORD64(second_time->dwHighDateTime) << 32)) / resolution;
  return (first_time_value == second_time_value);
}

BOOL CEFile::IsExist(LPCWSTR name) {
  WIN32_FIND_DATA status;
  return (GetStatus(name, &status));
}

BOOL CEFile::DeleteExist(LPCWSTR name) {
  BOOL result = FALSE;
  if (IsExist(name)) {
    result = CEFile::Remove(name);
  }
  return result;
}

BOOL CEFile::LockRange(DWORD pos, DWORD count) {
  BOOL result = FALSE;
  if (::LockFile(file_handle_, pos, 0, count, 0)) {
    result = TRUE;
  } else {
    CEFileError error(GetFileName());
  }
  return result;
}

BOOL CEFile::UnlockRange(DWORD pos, DWORD count) {
  BOOL result = FALSE;
  if (::UnlockFile(file_handle_, pos, 0, count, 0)) {
    result = TRUE;
  } else {
    CEFileError error(GetFileName());
  }
  return result;
}

BOOL CEFile::SetLength(DWORD new_length) {
  BOOL result = FALSE;
  if (Seek(new_length, eFileBegin)) {
    if (::SetEndOfFile(file_handle_)) {
      result = TRUE;
    } else {
      CEFileError error(GetFileName());
    }
  }
  return result;
}

BOOL CEFile::Rename(LPCWSTR old_name, LPCWSTR new_name) {
  BOOL result = FALSE;
  CString path_old = old_name;
  CString path_new = new_name;
  if (::MoveFile(LPCWSTR(path_old), LPCWSTR(path_new))) {
    result = TRUE;
  } else {
    CEFileError error(old_name);
  }
  return result;
}

BOOL CEFile::Remove(LPCWSTR lpsz_file_name) {
  BOOL result = FALSE;
  if (::DeleteFile(lpsz_file_name)) {
    result = TRUE;
  } else {
    CEFileError error(lpsz_file_name);
  }
  return result;
}

BOOL CEFile::RemoveFolder(LPCWSTR lpsz_folder_name) {
  BOOL result = FALSE;
  if (::RemoveDirectory(lpsz_folder_name)) {
    result = TRUE;
  } else {
    CEFileError error(lpsz_folder_name);
  }
  return result;
}

int CEFile::GetFilesByMask(std::vector<CString>* names, LPCWSTR path, BOOL include_folders) {
  CString current_dir;
  BOOL include_directories = FALSE;
  CEFile::GetCurrentFolder(&current_dir);
  current_dir += path;
  WIN32_FIND_DATA find_file_data;
  HANDLE handle;
  handle = FindFirstFile(current_dir, &find_file_data);
  while (handle != INVALID_HANDLE_VALUE)  // First file find for enumeration
  {
    if ((find_file_data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) > 0) {
      include_directories = TRUE;
    } else {
      include_directories = FALSE;
    }
    if (include_folders == include_directories) {
      if (_tcscmp(find_file_data.cFileName, _T( "." )) != 0 && _tcscmp(find_file_data.cFileName, _T( ".." )) != 0) {
        names->push_back(find_file_data.cFileName);
      }
    }
    if (!FindNextFile(handle, &find_file_data)) {
      break;
    }
  }
  FindClose(handle);
  return size_utils::CheckedSize<int>(names->size());
}

BOOL CEFile::GetCurrentFolder(CString* text_output) {
  BOOL result = FALSE;
  text_output->Empty();
  DWORD buffer_size = ::GetCurrentDirectory(0, NULL);
  buffer_size++;
  if (::GetCurrentDirectory(buffer_size, text_output->GetBufferSetLength(buffer_size))) {
    result = TRUE;
  } else {
    CEError error;
    error.ShowError();
  }
  text_output->ReleaseBuffer();
  CEHelper::CompleteSlash(text_output);
  return result;
}

CString CEFile::GetCurrentFolder() {
  CString path;
  if (!GetCurrentFolder(&path)) {
    path.Empty();
  }
  return path;
}

BOOL CEFile::IsDriveName(LPCWSTR name) {
  BOOL result = FALSE;
  size_t size = _tcslen(name);
  if (size > 1 && size < 4) {
    if (name[1] == 0x3a) {
      result = TRUE;
    }
    if (size == 3 && name[2] != 92) {
      result = FALSE;
    }
  } else if (size > 4) {
    if (name[0] == 92 && name[1] == 92)  // Shared resource
    {
      if (CEHelper::CountTheSymbols(name, 92) == 3) {
        result = TRUE;
      }
    }
  }
  return result;
}

BOOL CEFile::PickTheFolder(CWnd* mfc_wnd, CString* folder) {
  BOOL result = FALSE;

  LPMALLOC p_malloc;
  BROWSEINFO bi;
  LPITEMIDLIST pidl;

  ::ZeroMemory(&bi, sizeof(bi));
  CString start_path;
  start_path = _T( "C:\\" );
  TCHAR selected_folder[MAX_PATH];
  memset(selected_folder, 0, sizeof(selected_folder));

  // Gets the Shell's default allocator
  if (::SHGetMalloc(&p_malloc) == NOERROR) {
    // Get help on BROWSEINFO struct - it's got all the bit settings.
    if (mfc_wnd != NULL) {
      bi.hwndOwner = mfc_wnd->m_hWnd;
    }
    bi.pidlRoot = NULL;
    bi.pszDisplayName = selected_folder;
    bi.lpszTitle = start_path;
    bi.ulFlags = 0x40 | BIF_RETURNFSANCESTORS | BIF_RETURNONLYFSDIRS | BIF_USENEWUI | BIF_EDITBOX;
    bi.lpfn = NULL;
    bi.lParam = (LPARAM)(LPCWSTR)start_path;
    // This next call issues the dialog box.
    if ((pidl = ::SHBrowseForFolder(&bi)) != NULL) {
      if (::SHGetPathFromIDList(pidl, selected_folder)) {
        // At this point pszBuffer contains the selected path
        folder->Empty();
        *folder = selected_folder;
        result = TRUE;
      }  // if
      // Free the PIDL allocated by SHBrowseForFolder.
      p_malloc->Free(pidl);
    }  // if
    // Release the shell's allocator.
    p_malloc->Release();
  }  // if
  return result;
}

BOOL CEFile::PickTheFile(CWnd* mfc_wnd, CString* folder, LPCWSTR mask) {
  BOOL result = FALSE;

  TCHAR file_path[MAX_PATH + 1];
  memset(file_path, 0, sizeof(file_path));

  OPENFILENAME open_file;  // initialization data
  memset(&open_file, 0, sizeof(open_file));

  open_file.lStructSize = sizeof(open_file);
  open_file.hwndOwner = mfc_wnd->GetSafeHwnd();
  open_file.lpstrFilter = mask;
  open_file.lpstrFile = file_path;
  open_file.nMaxFile = _countof(file_path);
  open_file.Flags = OFN_ENABLESIZING | OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;
  if (GetOpenFileName(&open_file)) {
    int size_file_name = size_utils::CheckedSize<int>(_tcslen(file_path));
    if (size_file_name > 0) {
      folder->Empty();
      _tcscpy(folder->GetBufferSetLength(size_file_name), file_path);
      folder->ReleaseBuffer();

      result = TRUE;
    }
  }
  return result;
}

void CEFile::ReplaceBadSymbols(StringPointer text_output) {
  text_output->Replace(_T( ":" ), _T( "-" ));   //  : -> -
  text_output->Replace(_T( "/" ), _T( "-" ));   //  / -> -
  text_output->Replace(_T( "\\" ), _T( "-" ));  //  \ -> -
  text_output->Replace(_T( "|" ), _T( "-" ));   //  | -> -
  text_output->Replace(_T( "<" ), _T( "( " ));  //  < -> (
  text_output->Replace(_T( ">" ), _T( " )" ));  //  > -> )
  text_output->Replace(_T( "\"" ), _T( "'" ));  //  " -> '
  text_output->Replace(_T( "*" ), _T( "+" ));   //  * -> +
  text_output->Replace(_T( "?" ), _T( "-" ));   //  ? -> -
}

BOOL CEFile::IsDots(LPCWSTR name) {
  if (_tcscmp(name, _T( "." )) != 0 && _tcscmp(name, _T( ".." )) != 0) {
    return FALSE;
  } else {
    return TRUE;
  }
}
