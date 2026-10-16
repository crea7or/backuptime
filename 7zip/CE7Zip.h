// Document modified at : Monday, May 03, 2010 9:23:19 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CE7Zip.h: interface for the CE7Zip class.
#pragma once

#include <mutex>

#include "../file_operations.h"
#include "Common/MyString.h"
#include "Common/MyVector.h"
#include "Common/Types.h"

struct CDirItem {
  UInt64 size;
  FILETIME c_time;
  FILETIME a_time;
  FILETIME m_time;
  UString name;
  UString full_path;
  UInt32 attrib;
  BY_HANDLE_FILE_INFORMATION identity;

  bool isDir() const {
    return (attrib & FILE_ATTRIBUTE_DIRECTORY) != 0;
  }
};
struct IOutStream;
struct IOutArchive;
class ArchiveInputStream;
class ArchiveOutputStream;
class CArchiveUpdateCallback;

class CE7Zip {
 public:

  CE7Zip();
  virtual ~CE7Zip();

  BOOL AddFileToArchive(LPCWSTR wstr_file_name, LPCWSTR wstr_full_path);
  BOOL CloseArhive(LPCWSTR wstr_archive_name, LPCWSTR library_path = L"7z.dll");

  int GetFileCount() const {
    return dir_items_.Size();
  }

  LPCWSTR GetArchiveName() {
    return name_.c_str();
  }

  void SetArchiveName(LPCWSTR name) {
    name_ = name;
  }

  void SetDestinationGuard(ItemRoot* guards) {
    destination_guards_ = guards;
  }

  file_ops::FailureDiagnostic GetFailureDiagnostic() const;

 protected:

  virtual HRESULT EncodeArchive(IOutStream* output, LPCWSTR library_path);
  HRESULT EncodeWithCompressor(IOutStream* output, IOutArchive* compressor);
  virtual BOOL ReadInput(HANDLE file, void* data, DWORD size, DWORD* read);
  virtual BOOL WriteOutput(HANDLE file, const void* data, DWORD size, DWORD* written);
  virtual BOOL FlushOutput(HANDLE file);
  virtual BOOL CloseOutput(HANDLE file);

  virtual void OnFileCheckpoint(file_ops::Checkpoint, const std::wstring&) {
  }

 private:

  friend class ArchiveInputStream;
  friend class ArchiveOutputStream;
  friend class CArchiveUpdateCallback;
  void CaptureFailure(LPCWSTR stage, LPCWSTR path, DWORD error);

  bool Cancelled() const {
    return cancelled_ && cancelled_();
  }

  std::wstring name_;
  CObjectVector<CDirItem> dir_items_;
  ItemRoot* destination_guards_ = nullptr;  // Observer owned by the active action.
  std::function<bool()> cancelled_;
  mutable std::mutex failure_mutex_;
  file_ops::FailureDiagnostic failure_ = {};
};

using ArchivePointer = CE7Zip*;
