// Document modified at : Friday, May 14, 2010 11:26:24 AM , by user : Pavel Sokolov , from computer : CREA7OR
// CE7Zip.cpp: implementation of the CE7Zip class.
#include "../engine/stdafx.h"

// Instantiate SDK GUIDs before any COM interface headers declare them.
// clang-format off
#include "Common/MyInitGuid.h"
// clang-format on

#include <atomic>
#include <memory>

#include "../item_root.h"
#include "7zip/Archive/IArchive.h"
#include "7zip/IPassword.h"
#include "CE7Zip.h"
#include "Common/IntToString.h"
#include "Common/MyCom.h"
#include "Common/StringConvert.h"
#include "Windows/DLL.h"
#include "Windows/FileDir.h"
#include "Windows/FileFind.h"
#include "Windows/FileName.h"
#include "Windows/NtCheck.h"
#include "Windows/PropVariant.h"
#include "Windows/PropVariantConversions.h"

// use another CLSIDs, if you want to support other formats (zip, rar, ...).
// {23170F69-40C1-278A-1000-000110070000}
DEFINE_GUID(CLSID_CFormat7z, 0x23170F69, 0x40C1, 0x278A, 0x10, 0x00, 0x00, 0x01, 0x10, 0x07, 0x00, 0x00);

using namespace NWindows;

typedef UINT32(WINAPI* CreateObjectFunc)(const GUID* cls_id, const GUID* interface_id, void** out_object);

namespace {
HRESULT IoError(LPCWSTR stage, LPCWSTR path) {
  const DWORD error = GetLastError();
  if (!file_ops::GetFailureDiagnostic().stage)
    file_ops::Fail(stage, path ? path : L"", error ? error : ERROR_GEN_FAILURE);
  return error ? HRESULT_FROM_WIN32(error) : E_FAIL;
}
}  // namespace

class ArchiveInputStream : public IInStream, public IStreamGetSize, public CMyUnknownImp {
 public:

  MY_UNKNOWN_IMP2(IInStream, IStreamGetSize)

  ArchiveInputStream(CE7Zip* owner, LPCWSTR path, const BY_HANDLE_FILE_INFORMATION& expected, std::shared_ptr<std::atomic<bool>> failed)
      : owner_(owner),
        file_(CreateFile(path, GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT, nullptr)),
        failed_(failed),
        input_path_(path) {
    if (file_.get() != INVALID_HANDLE_VALUE && GetFileInformationByHandle(file_.get(), &actual_)) {
      ready_ = file_ops::SameSnapshot(expected, actual_) &&
               !(actual_.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT));
      if (!ready_) {
        SetLastError(ERROR_FILE_INVALID);
      }
    }
    if (!ready_) {
      *failed_ = true;
      owner_->CaptureFailure(L"archive_input_open", path, GetLastError());
      IoError(L"archive_input_open", path);
    }
  }

  bool Ready() const {
    return ready_;
  }

  STDMETHOD(Read)(void* data, UInt32 size, UInt32* processed) {
    if (processed) {
      *processed = 0;
    }
    DWORD read = 0;
    if ((!data && size) || !owner_->ReadInput(file_.get(), data, static_cast<DWORD>(size), &read) || read > size) {
      *failed_ = true;
      owner_->CaptureFailure(L"archive_read", input_path_.c_str(), GetLastError());
      return IoError(L"archive_read", input_path_.c_str());
    }
    if (processed) {
      *processed = read;
    }
    return S_OK;
  }

  STDMETHOD(Seek)(Int64 offset, UInt32 origin, UInt64* position) {
    LARGE_INTEGER distance, result;
    distance.QuadPart = offset;
    if (origin > FILE_END || !SetFilePointerEx(file_.get(), distance, &result, origin)) {
      *failed_ = true;
      return E_FAIL;
    }
    if (position) {
      *position = result.QuadPart;
    }
    return S_OK;
  }

  STDMETHOD(GetSize)(UInt64* size) {
    if (!size) {
      return E_POINTER;
    }
    *size = (UInt64(actual_.nFileSizeHigh) << 32) | actual_.nFileSizeLow;
    return S_OK;
  }

 private:

  CE7Zip* owner_;
  file_ops::FileHandle file_;
  std::shared_ptr<std::atomic<bool>> failed_;
  BY_HANDLE_FILE_INFORMATION actual_ = {};
  bool ready_ = false;
  std::wstring input_path_;
};

class ArchiveOutputStream : public IOutStream, public CMyUnknownImp {
 public:

  MY_UNKNOWN_IMP1(IOutStream)

  ArchiveOutputStream(CE7Zip* owner, HANDLE file) : owner_(owner) {
    failed_ = !DuplicateHandle(GetCurrentProcess(), file, GetCurrentProcess(), &file_, 0, FALSE, DUPLICATE_SAME_ACCESS);
    if (failed_)
      owner_->CaptureFailure(L"archive_output_handle", owner_->GetArchiveName(), GetLastError());
  }

  ~ArchiveOutputStream() {
    if (file_ != INVALID_HANDLE_VALUE) {
      owner_->CloseOutput(file_);
    }
  }

  bool Finish() {
    if (file_ == INVALID_HANDLE_VALUE) {
      return false;
    }
    const bool flushed = !failed_ && owner_->FlushOutput(file_);
    if (!flushed && !failed_) {
      owner_->CaptureFailure(L"archive_flush", owner_->GetArchiveName(), GetLastError());
      IoError(L"archive_flush", owner_->GetArchiveName());
    }
    const HANDLE file = file_;
    file_ = INVALID_HANDLE_VALUE;
    const bool closed = owner_->CloseOutput(file) != FALSE;
    if (!closed) {
      owner_->CaptureFailure(L"archive_close", owner_->GetArchiveName(), GetLastError());
      IoError(L"archive_close", owner_->GetArchiveName());
    }
    return flushed && closed;
  }

  STDMETHOD(Write)(const void* data, UInt32 size, UInt32* processed) {
    if (processed) {
      *processed = 0;
    }
    if ((!data && size) || failed_) {
      failed_ = true;
      return E_FAIL;
    }
    DWORD total = 0;
    while (total < size) {
      DWORD written = 0;
      const DWORD remaining = static_cast<DWORD>(size) - total;
      if (!owner_->WriteOutput(file_, static_cast<const BYTE*>(data) + total, remaining, &written) || !written || written > remaining) {
        failed_ = true;
        owner_->CaptureFailure(L"archive_write", owner_->GetArchiveName(), GetLastError());
        return IoError(L"archive_write", owner_->GetArchiveName());
      }
      total += written;
      if (processed) {
        *processed = total;
      }
    }
    return S_OK;
  }

  STDMETHOD(Seek)(Int64 offset, UInt32 origin, UInt64* position) {
    LARGE_INTEGER distance, result;
    distance.QuadPart = offset;
    if (origin > FILE_END || !SetFilePointerEx(file_, distance, &result, origin)) {
      failed_ = true;
      return E_FAIL;
    }
    if (position) {
      *position = result.QuadPart;
    }
    return S_OK;
  }

  STDMETHOD(SetSize)(Int64 size) {
    LARGE_INTEGER zero = {}, previous = {}, length;
    length.QuadPart = size;
    if (size < 0 || !SetFilePointerEx(file_, zero, &previous, FILE_CURRENT) || !SetFilePointerEx(file_, length, nullptr, FILE_BEGIN)) {
      failed_ = true;
      return E_FAIL;
    }
    const bool resized = SetEndOfFile(file_) != FALSE;
    const bool restored = SetFilePointerEx(file_, previous, nullptr, FILE_BEGIN) != FALSE;
    if (!resized || !restored) {
      failed_ = true;
      return E_FAIL;
    }
    return S_OK;
  }

 private:

  CE7Zip* owner_;
  HANDLE file_ = INVALID_HANDLE_VALUE;
  bool failed_ = false;
};

/*

void PrintString(const UString &s)
{
  printf("%s", (LPCSTR)GetOemString(s));
}

void PrintString(const AString &s)
{
  printf("%s", (LPCSTR)s);
}

void PrintNewLine()
{
  PrintString("\n");
}

void PrintStringLn(const AString &s)
{
  PrintString(s);
  PrintNewLine();
}

void PrintError(const AString &s)
{
  PrintNewLine();
  PrintString(s);
  PrintNewLine();
}
*/

// static const wchar_t *kEmptyFileAlias = L"[Content]";

CE7Zip::CE7Zip() {
}

CE7Zip::~CE7Zip() {
}

//////////////////////////////////////////////////////////////
// Archive Creating callback class

class CArchiveUpdateCallback : public IArchiveUpdateCallback2, public ICryptoGetTextPassword2, public CMyUnknownImp {
 public:

  MY_UNKNOWN_IMP2(IArchiveUpdateCallback2, ICryptoGetTextPassword2)

  // IProgress
  STDMETHOD(SetTotal)(UInt64 size);
  STDMETHOD(SetCompleted)(const UInt64* complete_value);

  // IUpdateCallback2
  STDMETHOD(EnumProperties)(IEnumSTATPROPSTG** enumerator);
  STDMETHOD(GetUpdateItemInfo)(UInt32 index, Int32* new_data, Int32* new_properties, UInt32* index_in_archive);
  STDMETHOD(GetProperty)(UInt32 index, PROPID prop_id, PROPVARIANT* value);
  STDMETHOD(GetStream)(UInt32 index, ISequentialInStream** in_stream);
  STDMETHOD(SetOperationResult)(Int32 operation_result);
  STDMETHOD(GetVolumeSize)(UInt32 index, UInt64* size);
  STDMETHOD(GetVolumeStream)(UInt32 index, ISequentialOutStream** volume_stream);
  STDMETHOD(CryptoGetTextPassword2)(Int32* password_is_defined, BSTR* password);

 public:

  CRecordVector<UInt64> volumes_sizes_;
  UString vol_name_;
  UString vol_ext_;

  UString dir_prefix_;
  const CObjectVector<CDirItem>* dir_items_;

  bool password_is_defined_;
  UString password_;
  bool ask_password_;

  bool need_be_closed_ = false;

  UStringVector failed_files_;
  CRecordVector<HRESULT> failed_codes_;
  CE7Zip* owner_ = nullptr;
  std::shared_ptr<std::atomic<bool>> stream_failed_;
  std::atomic<bool> operation_failed_{false};

  CArchiveUpdateCallback() : password_is_defined_(false), ask_password_(false), dir_items_(0) {};

  ~CArchiveUpdateCallback() {
    Finilize();
  }

  HRESULT Finilize();

  void Init(const CObjectVector<CDirItem>* dir_items, CE7Zip* owner) {
    dir_items_ = dir_items;
    need_be_closed_ = false;
    failed_files_.Clear();
    failed_codes_.Clear();
    owner_ = owner;
    stream_failed_.reset(new std::atomic<bool>(false));
    operation_failed_ = false;
  }
};

STDMETHODIMP CArchiveUpdateCallback::SetTotal(UInt64 /* size */) {
  return owner_->Cancelled() ? E_ABORT : S_OK;
}

STDMETHODIMP CArchiveUpdateCallback::SetCompleted(const UInt64* /* completeValue */) {
  return owner_->Cancelled() ? E_ABORT : S_OK;
}

STDMETHODIMP CArchiveUpdateCallback::EnumProperties(IEnumSTATPROPSTG** /* enumerator */) {
  return E_NOTIMPL;
}

STDMETHODIMP CArchiveUpdateCallback::GetUpdateItemInfo(UInt32 /* index */,
                                                       Int32* new_data,
                                                       Int32* new_properties,
                                                       UInt32* index_in_archive) {
  if (new_data != NULL)
    *new_data = BoolToInt(true);
  if (new_properties != NULL)
    *new_properties = BoolToInt(true);
  if (index_in_archive != NULL)
    *index_in_archive = (UInt32)-1;
  return S_OK;
}

STDMETHODIMP CArchiveUpdateCallback::GetProperty(UInt32 index, PROPID prop_id, PROPVARIANT* value) {
  NWindows::NCOM::CPropVariant prop;

  if (prop_id == kpidIsAnti) {
    prop = false;
    prop.Detach(value);
    return S_OK;
  }

  {
    const CDirItem& dir_item = (*dir_items_)[index];
    switch (prop_id) {
      case kpidPath:
        prop = dir_item.name;
        break;
      case kpidIsDir:
        prop = dir_item.isDir();
        break;
      case kpidSize:
        prop = dir_item.size;
        break;
      case kpidAttrib:
        prop = dir_item.attrib;
        break;
      case kpidCTime:
        prop = dir_item.c_time;
        break;
      case kpidATime:
        prop = dir_item.a_time;
        break;
      case kpidMTime:
        prop = dir_item.m_time;
        break;
    }
  }
  prop.Detach(value);
  return S_OK;
}

HRESULT CArchiveUpdateCallback::Finilize() {
  if (need_be_closed_) {
    //		PrintNewLine();
    need_be_closed_ = false;
  }
  return S_OK;
}

// static void GetStream2(const wchar_t *name)
//{
//	PrintString("Compressing  ");
//	if (name[0] == 0)
// name = _T("[Content]");
//	PrintString(name);
//}

STDMETHODIMP CArchiveUpdateCallback::GetStream(UInt32 index, ISequentialInStream** in_stream) {
  if (!in_stream) {
    return E_POINTER;
  }
  *in_stream = nullptr;
  if (index >= static_cast<UInt32>(dir_items_->Size())) {
    *stream_failed_ = true;
    return E_INVALIDARG;
  }
  RINOK(Finilize());

  const CDirItem& dir_item = (*dir_items_)[index];
  //	GetStream2(dirItem.Name);

  if (dir_item.isDir())
    return S_OK;

  try {
    UString path = dir_prefix_ + dir_item.full_path;
    ArchiveInputStream* in_stream_spec = new ArchiveInputStream(owner_, path, dir_item.identity, stream_failed_);
    CMyComPtr<ISequentialInStream> in_stream_loc(in_stream_spec);
    if (!in_stream_spec->Ready()) {
      DWORD sys_error = ::GetLastError();
      failed_codes_.Add(sys_error);
      failed_files_.Add(path);
      // if (systemError == ERROR_SHARING_VIOLATION)
      //			{
      //				PrintNewLine();
      //				PrintError("WARNING: can't open file");
      // PrintString(NError::MyFormatMessageW(systemError));
      return S_FALSE;
      //			}
      // return sysError;
    }
    *in_stream = in_stream_loc.Detach();
  } catch (...) {
    *stream_failed_ = true;
    return E_OUTOFMEMORY;
  }
  return S_OK;
}

STDMETHODIMP CArchiveUpdateCallback::SetOperationResult(Int32 operation_result) {
  need_be_closed_ = true;
  if (operation_result != NArchive::NUpdate::NOperationResult::kOK) {
    operation_failed_ = true;
  }
  return S_OK;
}

STDMETHODIMP CArchiveUpdateCallback::GetVolumeSize(UInt32 index, UInt64* size) {
  if (volumes_sizes_.Size() == 0)
    return S_FALSE;
  if (index >= (UInt32)volumes_sizes_.Size())
    index = volumes_sizes_.Size() - 1;
  *size = volumes_sizes_[index];
  return S_OK;
}

STDMETHODIMP CArchiveUpdateCallback::GetVolumeStream(UInt32, ISequentialOutStream** volume_stream) {
  // The action supports a single owned output. Never create unguarded side
  // volumes in the working directory if a compressor requests this interface.
  *stream_failed_ = true;
  if (!volume_stream) {
    return E_POINTER;
  }
  *volume_stream = nullptr;
  return E_NOTIMPL;
}

STDMETHODIMP CArchiveUpdateCallback::CryptoGetTextPassword2(Int32* password_is_defined, BSTR* password) {
  if (!password_is_defined_) {
    if (ask_password_) {
      // You can ask real password here from user
      // Password = GetPassword(OutStream);
      // PasswordIsDefined = true;
      //			PrintError("Password is not defined");
      return E_ABORT;
    }
  }
  *password_is_defined = BoolToInt(password_is_defined_);
  return StringToBstr(password_, password);
}

BOOL CE7Zip::AddFileToArchive(LPCWSTR name, LPCWSTR path) {
  CDirItem item;
  if (!path || !file_ops::ReadIdentity(path, &item.identity) || (item.identity.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT)) {
    return FALSE;
  }
  item.attrib = item.identity.dwFileAttributes;
  item.size = (UInt64(item.identity.nFileSizeHigh) << 32) | item.identity.nFileSizeLow;
  item.c_time = item.identity.ftCreationTime;
  item.a_time = item.identity.ftLastAccessTime;
  item.m_time = item.identity.ftLastWriteTime;
  item.name = name;
  item.full_path = path;
  dir_items_.Add(item);
  return TRUE;
}

BOOL CE7Zip::CloseArhive(LPCWSTR path, LPCWSTR library_path) {
  if (!path) {
    SetLastError(ERROR_INVALID_PARAMETER);
    return FALSE;
  }
  name_ = path;
  {
    std::lock_guard<std::mutex> lock(failure_mutex_);
    failure_ = {};
  }
  cancelled_ = file_ops::CancellationProbe();
  std::wstring target, parent, canonical;
  ItemRoot local_guards;
  ItemRoot* guards = destination_guards_ ? destination_guards_ : &local_guards;
  if (!file_ops::OrdinaryPath(path, &target) || !file_ops::Parent(target, &parent) ||
      !file_ops::ResolveGuarded(parent, guards, &canonical)) {
    return FALSE;
  }
  BY_HANDLE_FILE_INFORMATION old_output = {};
  const bool output_exists = file_ops::ReadIdentity(target, &old_output, true);
  if (!output_exists && GetLastError() != ERROR_FILE_NOT_FOUND && GetLastError() != ERROR_PATH_NOT_FOUND) {
    return FALSE;
  }
  for (int i = 0; i < dir_items_.Size(); ++i) {
    std::wstring source;
    if (!file_ops::OrdinaryPath(dir_items_[i].full_path, &source) || source == target ||
        (output_exists && file_ops::SameFile(dir_items_[i].identity, old_output))) {
      return FALSE;
    }
  }
  if (!file_ops::EnsureDirectory(parent, guards)) {
    return FALSE;
  }
  const file_ops::Observer observe = [this](file_ops::Checkpoint point, const std::wstring& name) {
    OnFileCheckpoint(point, name);
  };
  file_ops::StagedFile staged;
  if (!staged.Create(target, observe)) {
    return FALSE;
  }
  ArchiveOutputStream* stream = new ArchiveOutputStream(this, staged.get());
  CMyComPtr<IOutStream> output(stream);
  HRESULT encoded = E_FAIL;
  try {
    encoded = EncodeArchive(output, library_path);
  } catch (...) {}
  const bool finished = stream->Finish();
  if (encoded != S_OK || !finished) {
    const auto failure = GetFailureDiagnostic();
    if (failure.stage && !file_ops::GetFailureDiagnostic().stage)
      file_ops::Fail(failure.stage, failure.path, failure.error);
    if (!file_ops::GetFailureDiagnostic().stage)
      file_ops::Fail(encoded != S_OK ? L"archive_encode" : L"archive_finish",
                     target,
                     HRESULT_FACILITY(encoded) == FACILITY_WIN32 ? HRESULT_CODE(encoded) : ERROR_GEN_FAILURE);
    return FALSE;
  }
  OnFileCheckpoint(file_ops::Checkpoint::temporary_copied, staged.path());
  return staged.Publish(target, guards, FALSE, observe) ? TRUE : FALSE;
}

void CE7Zip::CaptureFailure(LPCWSTR stage, LPCWSTR path, DWORD error) {
  const DWORD previous = GetLastError();
  {
    std::lock_guard<std::mutex> lock(failure_mutex_);
    if (!failure_.stage) {
      failure_.stage = stage;
      failure_.error = error ? error : ERROR_GEN_FAILURE;
      wcsncpy_s(failure_.path, path ? path : L"", _TRUNCATE);
      failure_.path_attributes = path ? GetFileAttributesW(path) : INVALID_FILE_ATTRIBUTES;
    }
  }
  SetLastError(previous);
}

file_ops::FailureDiagnostic CE7Zip::GetFailureDiagnostic() const {
  std::lock_guard<std::mutex> lock(failure_mutex_);
  return failure_;
}

HRESULT CE7Zip::EncodeArchive(IOutStream* output, LPCWSTR library_path) {
  NWindows::NDLL::CLibrary library;
  if (!library_path || !library.Load(library_path)) {
    CaptureFailure(L"archive_library", library_path, GetLastError());
    return E_FAIL;
  }
  CreateObjectFunc create = reinterpret_cast<CreateObjectFunc>(library.GetProc("CreateObject"));
  if (!create) {
    CaptureFailure(L"archive_factory", library_path, ERROR_PROC_NOT_FOUND);
    return E_FAIL;
  }
  CMyComPtr<IOutArchive> compressor;
  if (create(&CLSID_CFormat7z, &IID_IOutArchive, reinterpret_cast<void**>(&compressor)) != S_OK || !compressor) {
    return E_FAIL;
  }
  return EncodeWithCompressor(output, compressor);
}

HRESULT CE7Zip::EncodeWithCompressor(IOutStream* output, IOutArchive* compressor) {
  if (!compressor || !output) {
    return E_POINTER;
  }
  CArchiveUpdateCallback* callback = new CArchiveUpdateCallback;
  CMyComPtr<IArchiveUpdateCallback2> retained(callback);
  callback->Init(&dir_items_, this);
  const HRESULT result = compressor->UpdateItems(output, dir_items_.Size(), retained);
  const HRESULT finalized = callback->Finilize();
  return result == S_OK && finalized == S_OK && callback->failed_files_.Size() == 0 && !*callback->stream_failed_ &&
                 !callback->operation_failed_
             ? S_OK
             : E_FAIL;
}

BOOL CE7Zip::ReadInput(HANDLE file, void* data, DWORD size, DWORD* read) {
  return !Cancelled() && ReadFile(file, data, size, read, nullptr);
}

BOOL CE7Zip::WriteOutput(HANDLE file, const void* data, DWORD size, DWORD* written) {
  return !Cancelled() && WriteFile(file, data, size, written, nullptr);
}

BOOL CE7Zip::FlushOutput(HANDLE file) {
  return FlushFileBuffers(file);
}

BOOL CE7Zip::CloseOutput(HANDLE file) {
  return CloseHandle(file);
}
