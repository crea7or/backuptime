// Document modified at : Monday, May 03, 2010 9:23:19 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CE7Zip.h: interface for the CE7Zip class.
#pragma once

#include "../file_operations.h"
#include "Common/MyVector.h"

struct CDirItem;
struct IOutStream;
struct IOutArchive;
class ArchiveInputStream;
class ArchiveOutputStream;
class CArchiveUpdateCallback;

class CE7Zip {
 public:

  CE7Zip();
  virtual ~CE7Zip();

  BOOL AddFileToArchive(LPCWSTR lp_wstrFileName, LPCWSTR lp_wstrFullPath);
  BOOL CloseArhive(LPCWSTR lp_wstrArchiveName, LPCWSTR library_path = L"7z.dll");

  int GetFileCount() const {
    return dirItems.Size();
  }

  LPCWSTR GetArchiveName() {
    return m_csName;
  }

  void SetArchiveName(LPCWSTR lp_strName) {
    m_csName = lp_strName;
  }

  void SetDestinationGuard(ItemRoot* guards) {
    destination_guards_ = guards;
  }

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

  bool Cancelled() const {
    return cancelled_ && cancelled_();
  }

  CString m_csName;
  CObjectVector<CDirItem> dirItems;
  ItemRoot* destination_guards_ = nullptr;  // Observer owned by the active action.
  std::function<bool()> cancelled_;
};

typedef CE7Zip* LP7ZIP;
