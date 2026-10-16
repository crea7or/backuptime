#include "stdafx.h"

#include <winioctl.h>

#include <chrono>
#include <thread>

#include "fixture_adapter.h"

// Ported native matrix from regression.cpp. UI/persistence facade assertions stay
// in the desktop suite; these cases execute the same production engine headlessly.
namespace {
FILETIME BackupTime(uint64_t value) {
  return FILETIME{static_cast<DWORD>(value), static_cast<DWORD>(value >> 32)};
}

SYSTEMTIME CalendarTime(WORD year, WORD month, WORD day, WORD hour = 0, WORD minute = 0) {
  SYSTEMTIME time = {};
  time.wYear = year;
  time.wMonth = month;
  time.wDay = day;
  time.wHour = hour;
  time.wMinute = minute;
  return time;
}

void WriteFixture(const std::wstring& path, const std::string& contents) {
  std::ofstream stream(path.c_str(), std::ios::binary | std::ios::trunc);
  stream.write(contents.data(), static_cast<std::streamsize>(contents.size()));
  Check(stream.good(), "fixture write failed");
}

std::string ReadFixture(const std::wstring& path) {
  std::ifstream stream(path.c_str(), std::ios::binary);
  Check(stream.good(), ("fixture read failed: " + Utf8(path)).c_str());
  return std::string(std::istreambuf_iterator<char>(stream), std::istreambuf_iterator<char>());
}

std::wstring FixtureDirectory(const wchar_t* name) {
  wchar_t full[MAX_PATH];
  GUID guid = {};
  wchar_t unique[40] = {};
  Check(SUCCEEDED(CoCreateGuid(&guid)) && StringFromGUID2(guid, unique, 40) > 0, "unique fixture token");
  const std::wstring relative = std::wstring(L"..\\..\\tests\\headless-") + name + L"-" + unique;
  const DWORD length = GetFullPathName(relative.c_str(), MAX_PATH, full, nullptr);
  Check(length != 0 && length < MAX_PATH, "fixture path resolution");
  Check(CreateDirectory(full, nullptr) != FALSE, "exclusive fixture directory creation");
  return full;
}

uint64_t BackupTicks(const FILETIME& time) {
  return (uint64_t(time.dwHighDateTime) << 32) | time.dwLowDateTime;
}

void CreateJunction(const std::wstring& path, const std::wstring& target) {
  const DWORD attributes = GetFileAttributes(path.c_str());
  if (attributes != INVALID_FILE_ATTRIBUTES) {
    Check((attributes & FILE_ATTRIBUTE_DIRECTORY) && (attributes & FILE_ATTRIBUTE_REPARSE_POINT), "existing fixture is not a junction");
    Check(RemoveDirectory(path.c_str()), "old junction fixture cleanup");
  }
  Check(CreateDirectory(path.c_str(), nullptr) != FALSE, "junction directory fixture");

  struct MountPoint {
    DWORD tag;
    WORD length;
    WORD reserved;
    WORD substitute_offset;
    WORD substitute_length;
    WORD print_offset;
    WORD print_length;
    wchar_t names[2048];
  } data = {};

  const std::wstring substitute = L"\\??\\" + target;
  Check(substitute.size() + target.size() + 2 <= 2048, "junction fixture size");
  data.tag = IO_REPARSE_TAG_MOUNT_POINT;
  data.substitute_length = static_cast<WORD>(substitute.size() * sizeof(wchar_t));
  data.print_offset = data.substitute_length + sizeof(wchar_t);
  data.print_length = static_cast<WORD>(target.size() * sizeof(wchar_t));
  data.length = 8 + data.print_offset + data.print_length + sizeof(wchar_t);
  memcpy(data.names, substitute.c_str(), data.substitute_length);
  memcpy(reinterpret_cast<BYTE*>(data.names) + data.print_offset, target.c_str(), data.print_length);
  const HANDLE handle = CreateFile(
      path.c_str(), GENERIC_WRITE, 0, nullptr, OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT | FILE_FLAG_BACKUP_SEMANTICS, nullptr);
  Check(handle != INVALID_HANDLE_VALUE, "open junction fixture");
  DWORD returned = 0;
  const BOOL success = DeviceIoControl(handle, FSCTL_SET_REPARSE_POINT, &data, data.length + 8, nullptr, 0, &returned, nullptr);
  CloseHandle(handle);
  Check(success != FALSE, "create junction fixture");
}

void AddBackupFolder(FoldersContainer* folders, const std::wstring& path, BOOL content = TRUE) {
  FilesFolder* folder = new FilesFolder(path.c_str());
  folder->SetContent(content);
  folders->AddEntry(folder);
}

void SeedBackupProgress(AdvancedFilter* filter, const FILETIME& time) {
  filter->SetOptionOnlyNewAndModified(TRUE);
  filter->SetOptionCopyFullSourceEveryValue(10);
  filter->SetOptionCopyFullSourceEveryType(enTYPE_BACKUPS_COUNT);
  picojson::object object;
  filter->Save(object);
  object["time_of_last_backup"] = picojson::value(static_cast<int64_t>(BackupTicks(time)));
  object["time_of_last_full_backup"] = picojson::value(static_cast<int64_t>(BackupTicks(time)));
  object["backups_since_full_source"] = picojson::value(int64_t(2));
  Check(filter->Load(object), "backup progress fixture");
}

void CheckUnchangedProgress(AdvancedFilter* filter, const FILETIME& time) {
  picojson::object saved;
  filter->Save(saved);
  Check(BackupTicks(filter->GetTimeOfLastBackup()) == BackupTicks(time) && filter->GetBackupsSinceFullSource() == 2 &&
            static_cast<uint64_t>(picojson::getInt64(saved, "time_of_last_full_backup", 0)) == BackupTicks(time),
        "failed backup advanced time/count/full progress");
}

class ControlledArchive : public Action7zip {
 public:

  bool succeed_ = true;
  int writes_ = 0;
  int queued_files_ = -1;
  std::vector<int> destination_counts_;

 protected:

  BOOL WriteArchive(CE7Zip* archive, LPCWSTR path) override {
    ++writes_;
    queued_files_ = archive->GetFileCount();
    destination_counts_.push_back(queued_files_);
    if (!succeed_) {
      return FALSE;
    }
    WriteFixture(path, "controlled archive writer fixture");
    return TRUE;
  }
};


enum class ArchiveFault {
  none,
  short_write,
  compression,
  write_failure,
  zero_write,
  flush,
  close,
  missing_source,
  replaced_source,
  read_failure,
  callback_failure,
  side_volume,
  invalid_seek,
  exception,
  publication,
  foreign_temp,
  readonly_target,
  writable_hardlink,
  source_alias
};

class FixtureCompressor : public IOutArchive, public CMyUnknownImp {
 public:

  MY_UNKNOWN_IMP1(IOutArchive)

  explicit FixtureCompressor(ArchiveFault fault) : fault_(fault) {
  }

  STDMETHOD(GetFileTimeType)(UInt32* type) {
    *type = NFileTimeType::kWindows;
    return S_OK;
  }

  STDMETHOD(UpdateItems)(ISequentialOutStream* output, UInt32 count, IArchiveUpdateCallback* callback) {
    const char bytes[] = "fake archive fixture";
    UInt32 written = 0;
    output->Write(bytes, sizeof(bytes) - 1, &written);
    CMyComPtr<IOutStream> seekable;
    if (output->QueryInterface(IID_IOutStream, reinterpret_cast<void**>(&seekable)) != S_OK) {
      return E_FAIL;
    }
    seekable->Seek(0, FILE_BEGIN, nullptr);
    output->Write("FAKE", 4, &written);
    seekable->SetSize(sizeof(bytes) - 1);
    for (UInt32 i = 0; i < count; ++i) {
      CMyComPtr<ISequentialInStream> input;
      if (callback->GetStream(i, &input) == S_OK && input) {
        char buffer[64];
        UInt32 read = 0;
        input->Read(buffer, sizeof(buffer), &read);
      }
      callback->SetOperationResult(fault_ == ArchiveFault::callback_failure ? NArchive::NUpdate::NOperationResult::kError
                                                                            : NArchive::NUpdate::NOperationResult::kOK);
    }
    if (fault_ == ArchiveFault::invalid_seek) {
      seekable->Seek(-1, FILE_BEGIN, nullptr);
    }
    if (fault_ == ArchiveFault::side_volume) {
      CMyComPtr<IArchiveUpdateCallback2> volumes;
      if (callback->QueryInterface(IID_IArchiveUpdateCallback2, reinterpret_cast<void**>(&volumes)) != S_OK) {
        return E_FAIL;
      }
      CMyComPtr<ISequentialOutStream> volume;
      volumes->GetVolumeStream(0, &volume);
      if (volume) {
        return E_FAIL;
      }
    }
    // Intentionally ignore stream/callback errors: adapter checks must remain
    // sticky even when a compressor reports S_OK after encountering an error.
    return fault_ == ArchiveFault::compression ? E_FAIL : S_OK;
  }

 private:

  ArchiveFault fault_;
};

class FaultArchive : public CE7Zip {
 public:

  ArchiveFault fault_ = ArchiveFault::none;
  std::wstring source_, foreign_;
  int write_calls_ = 0;
  file_ops::Observer observe_;
  bool threaded_ = false;

 protected:

  HRESULT EncodeArchive(IOutStream* output, LPCWSTR) override {
    if (fault_ == ArchiveFault::exception) {
      UInt32 written = 0;
      output->Write("partial", 7, &written);
      throw std::runtime_error("injected adapter interruption");
    }
    if (fault_ == ArchiveFault::missing_source || fault_ == ArchiveFault::replaced_source) {
      Check(DeleteFile(source_.c_str()), "archive missing/replaced source fixture");
      if (fault_ == ArchiveFault::replaced_source) {
        WriteFixture(source_, "replacement source must survive");
      }
    }
    CMyComPtr<IOutArchive> compressor(new FixtureCompressor(fault_));
    if (threaded_) {
      HRESULT result = E_FAIL;
      std::thread worker([&] {
        result = EncodeWithCompressor(output, compressor);
      });
      worker.join();
      return result;
    }
    return EncodeWithCompressor(output, compressor);
  }

  BOOL ReadInput(HANDLE file, void* data, DWORD size, DWORD* read) override {
    if (fault_ == ArchiveFault::read_failure) {
      *read = 0;
      SetLastError(ERROR_READ_FAULT);
      return FALSE;
    }
    return CE7Zip::ReadInput(file, data, size, read);
  }

  BOOL WriteOutput(HANDLE file, const void* data, DWORD size, DWORD* written) override {
    ++write_calls_;
    if (fault_ == ArchiveFault::zero_write) {
      *written = 0;
      return TRUE;
    }
    if (fault_ == ArchiveFault::write_failure && write_calls_ > 1) {
      *written = 0;
      SetLastError(ERROR_DISK_FULL);
      return FALSE;
    }
    return CE7Zip::WriteOutput(
        file,
        data,
        fault_ == ArchiveFault::short_write || fault_ == ArchiveFault::write_failure ? std::min<DWORD>(3, size) : size,
        written);
  }

  BOOL FlushOutput(HANDLE file) override {
    if (fault_ == ArchiveFault::flush) {
      SetLastError(ERROR_WRITE_FAULT);
      return FALSE;
    }
    return CE7Zip::FlushOutput(file);
  }

  BOOL CloseOutput(HANDLE file) override {
    const BOOL closed = CE7Zip::CloseOutput(file);
    return fault_ == ArchiveFault::close ? FALSE : closed;
  }

  void OnFileCheckpoint(file_ops::Checkpoint point, const std::wstring& path) override {
    if (fault_ == ArchiveFault::foreign_temp && point == file_ops::Checkpoint::temporary_name) {
      WriteFixture(path, "foreign temporary must survive");
      foreign_ = path;
    }
    if (observe_)
      observe_(point, path);
  }
};

void TestAtomicArchivePublication() {
  const std::wstring base =
      FixtureDirectory((L"atomic-archive-" + std::to_wstring(GetCurrentProcessId()) + L"-" + std::to_wstring(GetTickCount())).c_str());
  const ArchiveFault faults[] = {ArchiveFault::none,
                                 ArchiveFault::short_write,
                                 ArchiveFault::compression,
                                 ArchiveFault::write_failure,
                                 ArchiveFault::zero_write,
                                 ArchiveFault::flush,
                                 ArchiveFault::close,
                                 ArchiveFault::missing_source,
                                 ArchiveFault::replaced_source,
                                 ArchiveFault::read_failure,
                                 ArchiveFault::callback_failure,
                                 ArchiveFault::side_volume,
                                 ArchiveFault::invalid_seek,
                                 ArchiveFault::exception,
                                 ArchiveFault::publication,
                                 ArchiveFault::foreign_temp,
                                 ArchiveFault::readonly_target,
                                 ArchiveFault::writable_hardlink,
                                 ArchiveFault::source_alias};
  for (int i = 0; i < static_cast<int>(_countof(faults)); ++i) {
    const std::wstring root = base + L"\\" + std::to_wstring(i);
    const std::wstring source = root + L"\\source\\input.txt";
    const std::wstring output = faults[i] == ArchiveFault::source_alias ? source : root + L"\\output.7z";
    Check(CEFile::CreateFolder((root + L"\\source").c_str()), "atomic archive root");
    WriteFixture(source, "original input");
    if (faults[i] != ArchiveFault::source_alias) {
      WriteFixture(output, "last good archive");
    }
    const std::wstring original = root + L"\\outside-peer.txt";
    if (faults[i] == ArchiveFault::writable_hardlink) {
      Check(DeleteFile(output.c_str()), "archive hardlink output removal");
      WriteFixture(original, "last good archive");
      Check(CreateHardLink(output.c_str(), original.c_str(), nullptr), "archive hardlink fixture");
    }
    if (faults[i] == ArchiveFault::readonly_target) {
      Check(SetFileAttributes(output.c_str(), FILE_ATTRIBUTE_READONLY | FILE_ATTRIBUTE_HIDDEN), "archive readonly target");
    }
    FaultArchive archive;
    archive.fault_ = faults[i];
    archive.source_ = source;
    Check(archive.AddFileToArchive(L"input.txt", source.c_str()), "archive source snapshot");
    FilesFolder folder(root.c_str());
    ItemRoot guards;
    Check(guards.SetUp(&folder, FALSE) && guards.CreateLocaly(nullptr), "archive caller destination guard");
    archive.SetDestinationGuard(&guards);
    const HANDLE locked = faults[i] == ArchiveFault::publication
                              ? CreateFile(output.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr)
                              : INVALID_HANDLE_VALUE;
    Check(faults[i] != ArchiveFault::publication || locked != INVALID_HANDLE_VALUE, "archive publication lock");
    const BOOL published = archive.CloseArhive(output.c_str());
    if (locked != INVALID_HANDLE_VALUE) {
      CloseHandle(locked);
    }
    const bool success =
        faults[i] == ArchiveFault::none || faults[i] == ArchiveFault::short_write || faults[i] == ArchiveFault::writable_hardlink;
    Check((published != FALSE) == success, ("archive publication fault outcome: " + std::to_string(i)).c_str());
    Check(ReadFixture(output) == (success                                   ? "FAKE archive fixture"
                                  : faults[i] == ArchiveFault::source_alias ? "original input"
                                                                            : "last good archive"),
          "archive failure destroyed previous output");
    if (faults[i] == ArchiveFault::writable_hardlink) {
      Check(ReadFixture(original) == "last good archive", "archive replacement overwrote another hardlink name");
    }
    if (faults[i] == ArchiveFault::readonly_target) {
      Check((GetFileAttributes(output.c_str()) & (FILE_ATTRIBUTE_READONLY | FILE_ATTRIBUTE_HIDDEN)) ==
                (FILE_ATTRIBUTE_READONLY | FILE_ATTRIBUTE_HIDDEN),
            "archive failure changed output attributes");
    }
    if (faults[i] != ArchiveFault::missing_source && faults[i] != ArchiveFault::replaced_source) {
      Check(ReadFixture(source) == "original input", "archive publication modified source");
    }
    if (faults[i] == ArchiveFault::replaced_source) {
      Check(ReadFixture(source) == "replacement source must survive", "archive modified a replaced source");
    }
    if (!archive.foreign_.empty()) {
      Check(ReadFixture(archive.foreign_) == "foreign temporary must survive", "archive cleaned an unowned temporary");
    } else {
      WIN32_FIND_DATA found = {};
      const HANDLE find = FindFirstFile((root + L"\\bts*.tmp").c_str(), &found);
      if (find != INVALID_HANDLE_VALUE) {
        FindClose(find);
      }
      Check(find == INVALID_HANDLE_VALUE, "archive left an owned temporary");
    }
  }
  std::wstring parent;
  Check(file_ops::Parent(L"C:\\output.7z", &parent) && parent == L"C:\\", "archive drive-root parent became drive-relative");
  std::cout << "atomic archive publication, sticky compression/read/write errors, flush/close, source identity and cleanup passed\n";
}

void CheckNoOwnedTemporaries(const std::wstring& directory) {
  WIN32_FIND_DATA found = {};
  const HANDLE find = FindFirstFile((directory + L"\\bts*.tmp").c_str(), &found);
  if (find != INVALID_HANDLE_VALUE)
    FindClose(find);
  Check(find == INVALID_HANDLE_VALUE, "publication left an owned temporary name");
}

// Model only CopyFileEx's documented destination-link resolution. A foreign
// regular file stands in for the link object so this runs without link privilege;
// real native copying, callbacks and the production flag selection still run.

class ObservedDelete : public ActionDelete {
 public:

  std::function<void(file_ops::Checkpoint, const std::wstring&)> observe_;

  void OnFileCheckpoint(file_ops::Checkpoint point, const std::wstring& path) override {
    if (observe_) {
      observe_(point, path);
    }
  }
};

void TestDeleteIdentitySafety() {
  const std::wstring base =
      FixtureDirectory((L"safe-delete-" + std::to_wstring(GetCurrentProcessId()) + L"-" + std::to_wstring(GetTickCount())).c_str());
  for (int scenario = 0; scenario < 7; ++scenario) {
    const std::wstring root = base + L"\\" + std::to_wstring(scenario);
    Check(CEFile::CreateFolder(root.c_str()), "safe delete directory");
    const std::wstring selected = root + L"\\z-candidate";
    if (scenario == 2) {
      Check(CreateDirectory(selected.c_str(), nullptr), "safe delete child directory");
    } else {
      WriteFixture(selected, "original candidate");
    }
    WriteFixture(root + L"\\a-retain.txt", "stop after failure");
    if (scenario == 3 || scenario == 4 || scenario == 5 || scenario == 6) {
      Check(SetFileAttributes(selected.c_str(), FILE_ATTRIBUTE_READONLY | FILE_ATTRIBUTE_HIDDEN), "safe delete readonly fixture");
    }
    std::wstring peer = base + L"\\peer.txt";
    if (scenario == 3) {
      Check(CreateHardLink(peer.c_str(), selected.c_str(), nullptr), "delete peer fixture");
    }
    ObservedDelete remove;
    AddBackupFolder(remove.GetSourceFolders(), root);
    bool visited = false;
    remove.observe_ = [&](file_ops::Checkpoint point, const std::wstring& path) {
      if (visited || path != selected) {
        return;
      }
      if (point == file_ops::Checkpoint::before_delete && (scenario == 0 || scenario == 1)) {
        visited = true;
        if (scenario == 0) {
          Check(DeleteFile(path.c_str()), "delete replacement fixture");
        }
        WriteFixture(path, "new file after enumeration must survive");
      } else if (point == file_ops::Checkpoint::directory_unlocked && scenario == 2) {
        visited = true;
        Check(RemoveDirectory(path.c_str()) && CreateDirectory(path.c_str(), nullptr), "delete directory replacement fixture");
      } else if (point == file_ops::Checkpoint::before_disposition && (scenario == 5 || scenario == 6)) {
        visited = true;
        if (scenario == 6) {
          throw std::runtime_error("injected delete interruption");
        }
        // Metadata-only operations can still change this pinned file's flags.
        // Force disposition to fail after the app cleared read-only.
        Check(SetFileAttributes(path.c_str(), FILE_ATTRIBUTE_READONLY), "force disposition failure");
      }
    };
    const HANDLE locked =
        scenario == 4 ? CreateFile(selected.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr)
                      : INVALID_HANDLE_VALUE;
    Check(scenario != 4 || locked != INVALID_HANDLE_VALUE, "safe delete lock");
    bool succeeded = false, interrupted = false;
    try {
      succeeded = remove.StartAction(nullptr) != FALSE;
    } catch (const std::runtime_error&) {
      if (scenario != 6) {
        throw;
      }
      interrupted = true;
    }
    if (locked != INVALID_HANDLE_VALUE) {
      CloseHandle(locked);
    }
    Check(!succeeded && interrupted == (scenario == 6) && CEFile::IsExist(selected.c_str()),
          ("unsafe deletion accepted: " + std::to_string(scenario)).c_str());
    if (scenario != 2) {
      Check(ReadFixture(root + L"\\a-retain.txt") == "stop after failure", "delete continued after stale/failed file");
    }
    if (scenario >= 3) {
      Check((GetFileAttributes(selected.c_str()) & (FILE_ATTRIBUTE_READONLY | FILE_ATTRIBUTE_HIDDEN)) ==
                (FILE_ATTRIBUTE_READONLY | FILE_ATTRIBUTE_HIDDEN),
            "failed delete lost original attributes");
    }
    if (scenario == 3) {
      Check(ReadFixture(peer) == "original candidate" && (GetFileAttributes(peer.c_str()) & FILE_ATTRIBUTE_READONLY),
            "delete changed a hardlink peer");
    }
  }
  const std::wstring good = base + L"\\good";
  Check(CEFile::CreateFolder((good + L"\\empty").c_str()), "successful readonly delete directories");
  WriteFixture(good + L"\\file.txt", "delete this");
  WriteFixture(base + L"\\writable-peer.txt", "keep this peer");
  Check(CreateHardLink((good + L"\\writable-link.txt").c_str(), (base + L"\\writable-peer.txt").c_str(), nullptr),
        "writable delete hardlink");
  Check(SetFileAttributes((good + L"\\file.txt").c_str(), FILE_ATTRIBUTE_READONLY) &&
            SetFileAttributes((good + L"\\empty").c_str(), FILE_ATTRIBUTE_READONLY),
        "successful readonly flags");
  ActionDelete remove;
  AddBackupFolder(remove.GetSourceFolders(), good);
  remove.SetOptionDeleteReadOnly(FALSE);
  Check(!remove.StartAction(nullptr) && (GetFileAttributes((good + L"\\file.txt").c_str()) & FILE_ATTRIBUTE_READONLY),
        "disabled readonly deletion changed protected file");
  remove.SetOptionDeleteReadOnly(TRUE);
  Check(remove.StartAction(nullptr) && !CEFile::IsExist((good + L"\\file.txt").c_str()) && !CEFile::IsExist((good + L"\\empty").c_str()),
        "successful readonly deletion failed");
  Check(ReadFixture(base + L"\\writable-peer.txt") == "keep this peer", "writable hardlink deletion changed its peer");
  std::cout << "Delete stale files/directories, hardlinks, failed/exception attributes and successful readonly removal passed\n";
}

class ObservedCopy : public ActionCopy {
 public:

  std::function<void(file_ops::Checkpoint, const std::wstring&)> observe_;

  void OnFileCheckpoint(file_ops::Checkpoint point, const std::wstring& path) override {
    if (observe_) {
      observe_(point, path);
    }
  }
};

void TestNativeCopySafety() {
  const std::wstring base =
      FixtureDirectory((L"native-copy-" + std::to_wstring(GetCurrentProcessId()) + L"-" + std::to_wstring(GetTickCount())).c_str());
  const std::wstring source = base + L"\\source", target = base + L"\\target";
  Check(CEFile::CreateFolder(source.c_str()) && CEFile::CreateFolder(target.c_str()), "native copy directories");
  WriteFixture(source + L"\\payload.txt", "authoritative payload");
  WriteFixture(source + L"\\peer.txt", "protected source peer");
  WriteFixture(source + L"\\payload.txt:details", "alternate stream");
  Check(CreateHardLink((target + L"\\payload.txt").c_str(), (source + L"\\peer.txt").c_str(), nullptr), "copy hardlink fixture");
  Check(SetFileAttributes((source + L"\\peer.txt").c_str(), FILE_ATTRIBUTE_READONLY | FILE_ATTRIBUTE_HIDDEN), "copy peer attributes");
  ActionCopy copy;
  AddBackupFolder(copy.GetSourceFolders(), source);
  AddBackupFolder(copy.GetDestinationFolders(), target);
  const FILETIME baseline = BackupTime(132000000000000000ULL);
  SeedBackupProgress(&copy, baseline);
  Check(!copy.StartAction(nullptr) && ReadFixture(source + L"\\peer.txt") == "protected source peer" &&
            (GetFileAttributes((source + L"\\peer.txt").c_str()) & (FILE_ATTRIBUTE_READONLY | FILE_ATTRIBUTE_HIDDEN)) ==
                (FILE_ATTRIBUTE_READONLY | FILE_ATTRIBUTE_HIDDEN),
        "native copy changed a read-only source hardlink peer");
  CheckUnchangedProgress(&copy, baseline);
  Check(SetFileAttributes((source + L"\\peer.txt").c_str(), FILE_ATTRIBUTE_HIDDEN), "writable peer fixture");
  Check(copy.StartAction(nullptr) && ReadFixture(target + L"\\payload.txt") == "authoritative payload" &&
            ReadFixture(source + L"\\peer.txt") == "protected source peer" &&
            (GetFileAttributes((source + L"\\peer.txt").c_str()) & FILE_ATTRIBUTE_HIDDEN) &&
            ReadFixture(target + L"\\payload.txt:details") == "alternate stream",
        "native replacement changed source or lost metadata/streams");
  Check(DeleteFile((target + L"\\payload.txt").c_str()) &&
            CreateHardLink((target + L"\\payload.txt").c_str(), (source + L"\\payload.txt").c_str(), nullptr),
        "equal metadata copy link");
  Check(copy.StartAction(nullptr), "incremental copy could not break source/target hardlink");
  WriteFixture(target + L"\\payload.txt", "target edit");
  Check(ReadFixture(source + L"\\payload.txt") == "authoritative payload", "incremental copy retained source/target hardlink");

  ObservedCopy substituted;
  AddBackupFolder(substituted.GetSourceFolders(), source + L"\\payload.txt");
  AddBackupFolder(substituted.GetDestinationFolders(), target);
  std::wstring foreign;
  substituted.observe_ = [&](file_ops::Checkpoint point, const std::wstring& path) {
    if (point == file_ops::Checkpoint::temporary_copied) {
      Check(DeleteFile(path.c_str()), "copy temporary substitution");
      WriteFixture(path, "foreign temporary");
      foreign = path;
    }
  };
  Check(!substituted.StartAction(nullptr) && !foreign.empty() && ReadFixture(foreign) == "foreign temporary" &&
            ReadFixture(target + L"\\payload.txt") == "target edit",
        "copy published/cleaned a substituted temporary");
  substituted.observe_ = file_ops::Observer();
  const HANDLE locked = CreateFile((target + L"\\payload.txt").c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
  Check(locked != INVALID_HANDLE_VALUE, "native copy locked target");
  const BOOL replaced = substituted.StartAction(nullptr);
  CloseHandle(locked);
  Check(!replaced && ReadFixture(target + L"\\payload.txt") == "target edit", "failed native replacement damaged old output");

  const std::wstring external = base + L"\\external";
  Check(CEFile::CreateFolder(external.c_str()), "copy external directory");
  WriteFixture(external + L"\\keep.txt", "external unchanged");
  const std::wstring junction = base + L"\\junction";
  CreateJunction(junction, external);
  ActionCopy unsafe;
  AddBackupFolder(unsafe.GetSourceFolders(), source);
  AddBackupFolder(unsafe.GetDestinationFolders(), base + L"\\must-not-create");
  AddBackupFolder(unsafe.GetDestinationFolders(), junction);
  Check(!unsafe.StartAction(nullptr) && !CEFile::IsExist((base + L"\\must-not-create").c_str()) &&
            !CEFile::IsExist((external + L"\\payload.txt").c_str()),
        "copy preflight followed a destination junction or mutated another target");
  Check(CEFile::CreateFolder((source + L"\\child").c_str()), "child source directory");
  WriteFixture(source + L"\\child\\keep.txt", "child payload");
  CreateJunction(target + L"\\child", external);
  Check(!copy.StartAction(nullptr) && ReadFixture(external + L"\\keep.txt") == "external unchanged",
        "copy followed destination child junction");
  Check(RemoveDirectory((target + L"\\child").c_str()) && RemoveDirectory(junction.c_str()), "copy junction cleanup");

  for (const std::wstring& destination : {source, source + L"\\mirror", base}) {
    ActionCopy overlap;
    AddBackupFolder(overlap.GetSourceFolders(), source);
    AddBackupFolder(overlap.GetDestinationFolders(), destination);
    Check(!overlap.StartAction(nullptr), "copy accepted equal or overlapping roots");
  }
  Check(!CEFile::IsExist((source + L"\\mirror").c_str()), "overlap preflight created target inside source");
  ActionCopy selected;
  AddBackupFolder(selected.GetSourceFolders(), source + L"\\payload.txt");
  AddBackupFolder(selected.GetDestinationFolders(), source + L"\\selected-backup");
  Check(selected.StartAction(nullptr) && ReadFixture(source + L"\\selected-backup\\payload.txt") == "authoritative payload",
        "safe selected-file copy to a child directory was rejected");
  ActionCopy alias;
  AddBackupFolder(alias.GetSourceFolders(), source + L"\\payload.txt");
  AddBackupFolder(alias.GetDestinationFolders(), source);
  Check(!alias.StartAction(nullptr), "selected file could replace its own source name");
  const std::wstring link = base + L"\\file-link";
  if (CreateSymbolicLink(link.c_str(), (external + L"\\keep.txt").c_str(), 0)) {
    ActionCopy link_copy;
    AddBackupFolder(link_copy.GetSourceFolders(), link);
    AddBackupFolder(link_copy.GetDestinationFolders(), base + L"\\link-output");
    const BOOL copied_link = link_copy.StartAction(nullptr);
    Check(ReadFixture(external + L"\\keep.txt") == "external unchanged", "file link copy modified its referent");
    if (copied_link) {
      Check(GetFileAttributes((base + L"\\link-output\\file-link").c_str()) & FILE_ATTRIBUTE_REPARSE_POINT,
            "file link copy followed the referent");
    } else {
      Check(!CEFile::IsExist((base + L"\\link-output\\file-link").c_str()), "failed link copy left an output");
    }
    Check(DeleteFile(link.c_str()), "file link fixture cleanup");
    std::cout << "file symbolic-link copy result: " << copied_link << " (privilege/provider dependent)\n";
  } else {
    std::cout << "file symbolic-link fixture unavailable on this host\n";
  }
  std::cout << "native Copy hardlinks, staged failures, streams, guarded targets, overlaps and selected-file mapping passed\n";
}

class ObservedSync : public ActionSync {
 public:

  std::function<void(Checkpoint, const std::wstring&)> observe_;

 protected:

  void OnCheckpoint(Checkpoint point, const std::wstring& path) override {
    if (observe_) {
      observe_(point, path);
    }
  }
};

void TestBoundedAndCancelledOperations() {
  Job waiting;
  std::atomic<bool> attempted(false), returned(false), accepted(false);
  std::thread waiter;
  bool cancelled_while_queued = false;
  {
    file_ops::Operation held(nullptr);
    Check(static_cast<bool>(held), "initial file-operation lease");
    waiter = std::thread([&] {
      attempted = true;
      file_ops::Operation queued(&waiting);
      accepted = static_cast<bool>(queued);
      returned = true;
    });
    while (!attempted)
      std::this_thread::yield();
    waiting.RequestCancel();
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(2);
    while (!returned && std::chrono::steady_clock::now() < deadline)
      std::this_thread::yield();
    cancelled_while_queued = returned;
  }
  waiter.join();
  Check(cancelled_while_queued && !accepted, "waiting operation ignored cancellation or acquired occupied lease");
  {
    Job archive_job;
    file_ops::Operation operation(&archive_job);
    const auto probe = file_ops::CancellationProbe();
    archive_job.RequestCancel();
    bool cancelled = false;
    std::thread compressor([&] {
      cancelled = probe();
    });
    compressor.join();
    Check(cancelled, "compressor thread lost captured cancellation context");
  }
  {
    file_ops::Operation retry(nullptr);
    Check(static_cast<bool>(retry), "cancelled lease blocked a later operation");
  }
  const std::wstring base =
      FixtureDirectory((L"cancelled-files-" + std::to_wstring(GetCurrentProcessId()) + L"-" + std::to_wstring(GetTickCount())).c_str());
  const file_ops::Checkpoint checkpoints[] = {file_ops::Checkpoint::scan_entry,
                                              file_ops::Checkpoint::temporary_name,
                                              file_ops::Checkpoint::copy_progress,
                                              file_ops::Checkpoint::temporary_copied,
                                              file_ops::Checkpoint::before_prune,
                                              file_ops::Checkpoint::before_delete,
                                              file_ops::Checkpoint::directory_unlocked};
  for (size_t i = 0; i < _countof(checkpoints); ++i) {
    const std::wstring root = base + L"\\" + std::to_wstring(i), source = root + L"\\source", target = root + L"\\target";
    Check(CEFile::CreateFolder(source.c_str()) && CEFile::CreateFolder(target.c_str()), "cancel fixture directories");
    WriteFixture(source + L"\\data.txt", "new source data");
    WriteFixture(target + L"\\data.txt", "old backup");
    Check(CreateDirectory((target + L"\\obsolete").c_str(), nullptr) || GetLastError() == ERROR_ALREADY_EXISTS,
          "cancel deletion directory");
    ObservedSync sync;
    Job job;
    AddBackupFolder(sync.GetSourceFolders(), source);
    AddBackupFolder(sync.GetDestinationFolders(), target);
    sync.observe_ = [&](file_ops::Checkpoint point, const std::wstring&) {
      if (point == checkpoints[i])
        job.RequestCancel();
    };
    const FILETIME progress = sync.GetTimeOfLastBackup();
    Check(!sync.StartAction(&job) && job.IsCancelled() && BackupTicks(progress) == BackupTicks(sync.GetTimeOfLastBackup()) &&
              CEFile::IsExist((target + L"\\obsolete").c_str()) && ReadFixture(source + L"\\data.txt") == "new source data",
          "cancelled mirror advanced progress or pruned target");
    if (i < 4)
      Check(ReadFixture(target + L"\\data.txt") == "old backup", "cancelled copy published incomplete output");
    sync.observe_ = nullptr;
    Check(sync.StartAction(nullptr) && ReadFixture(target + L"\\data.txt") == "new source data" &&
              !CEFile::IsExist((target + L"\\obsolete").c_str()),
          "cancelled mirror could not be retried");
  }
  const std::wstring deletion = base + L"\\delete";
  Check(CEFile::CreateFolder(deletion.c_str()), "cancelled Delete fixture");
  WriteFixture(deletion + L"\\keep.txt", "source must survive");
  Check(SetFileAttributes((deletion + L"\\keep.txt").c_str(), FILE_ATTRIBUTE_READONLY | FILE_ATTRIBUTE_HIDDEN), "cancelled attributes");
  ObservedDelete remove;
  Job removing;
  AddBackupFolder(remove.GetSourceFolders(), deletion);
  remove.observe_ = [&](file_ops::Checkpoint point, const std::wstring&) {
    if (point == file_ops::Checkpoint::before_disposition)
      removing.RequestCancel();
  };
  Check(!remove.StartAction(&removing) && ReadFixture(deletion + L"\\keep.txt") == "source must survive" &&
            (GetFileAttributes((deletion + L"\\keep.txt").c_str()) & (FILE_ATTRIBUTE_READONLY | FILE_ATTRIBUTE_HIDDEN)) ==
                (FILE_ATTRIBUTE_READONLY | FILE_ATTRIBUTE_HIDDEN),
        "cancelled Delete changed source or lost attributes");
  std::cout << "cancelled leases/scans/copies/pruning, ownership and retry passed\n";
}

void TestFileResourceBudgets() {
  const std::wstring base =
      FixtureDirectory((L"resource-budget-" + std::to_wstring(GetCurrentProcessId()) + L"-" + std::to_wstring(GetTickCount())).c_str());
  const std::wstring source = base + L"\\source", target = base + L"\\target";
  Check(CEFile::CreateFolder(source.c_str()) && CEFile::CreateFolder(target.c_str()), "resource fixture roots");
  WriteFixture(source + L"\\file.txt", "stream source");
  WriteFixture(target + L"\\retain.txt", "retain on resource failure");
  for (int i = 0; i < 32; ++i)
    Check(CreateDirectory((source + L"\\dir-" + std::to_wstring(i)).c_str(), nullptr) || GetLastError() == ERROR_ALREADY_EXISTS,
          "resource directory fixture");
  ActionSync sync;
  AddBackupFolder(sync.GetSourceFolders(), source);
  AddBackupFolder(sync.GetDestinationFolders(), target);
  {
    file_ops::DirectoryBudget budget(12);
    const FILETIME progress = sync.GetTimeOfLastBackup();
    Check(!sync.StartAction(nullptr) && ReadFixture(target + L"\\retain.txt") == "retain on resource failure" &&
              !CEFile::IsExist((target + L"\\file.txt").c_str()) && BackupTicks(progress) == BackupTicks(sync.GetTimeOfLastBackup()),
          "guard exhaustion mutated backup or advanced progress");
    const auto usage = file_ops::GetResourceUsage();
    Check(usage.directory_limit_exceeded && usage.directory_handles == 0 && usage.peak_directory_handles <= 12,
          "directory guard budget leaked or was exceeded");
  }
  Check(sync.StartAction(nullptr), "directory budget failure did not recover");
  for (int i = 0; i < 24; ++i)
    WriteFixture(source + L"\\file.txt:stream-" + std::to_wstring(i), std::to_string(i));
  WriteFixture(source + L"\\file.txt:empty", "");
  Check(SetFileAttributes((source + L"\\file.txt").c_str(), FILE_ATTRIBUTE_READONLY | FILE_ATTRIBUTE_HIDDEN), "readonly stream source");
  ObservedCopy copy;
  AddBackupFolder(copy.GetSourceFolders(), source);
  const std::wstring copied = base + L"\\copied";
  AddBackupFolder(copy.GetDestinationFolders(), copied);
  Check(copy.StartAction(nullptr), "bounded stream copy failed");
  const auto usage = file_ops::GetResourceUsage();
  Check(usage.directory_handles == 0 && usage.copy_stream_handles == 0 && usage.peak_copy_stream_handles == 1,
        "copy retained completed alternate stream handles");
  for (int i = 0; i < 24; ++i)
    Check(ReadFixture(copied + L"\\file.txt:stream-" + std::to_wstring(i)) == std::to_string(i), "bounded stream copy lost data");
  Check(ReadFixture(copied + L"\\file.txt:empty").empty(), "empty alternate stream lost");
  Check(SetFileAttributes((copied + L"\\file.txt").c_str(), FILE_ATTRIBUTE_NORMAL), "resource failure target attributes");
  WriteFixture(copied + L"\\file.txt", "previous backup");
  copy.observe_ = [](file_ops::Checkpoint point, const std::wstring&) {
    if (point == file_ops::Checkpoint::copy_progress)
      throw std::bad_alloc();
  };
  Check(!copy.StartAction(nullptr) && ReadFixture(copied + L"\\file.txt") == "previous backup" &&
            file_ops::GetResourceUsage().copy_stream_handles == 0 && file_ops::GetResourceUsage().directory_handles == 0,
        "stream allocation failure damaged old output or leaked handles");
  std::cout << "guard budget failure/recovery and 25 alternate streams with one retained stream handle passed\n";
}

int enumeration_calls = 0;
DWORD enumeration_failure = ERROR_INVALID_PARAMETER;

HANDLE WINAPI
FallbackEnumeration(LPCWSTR pattern, FINDEX_INFO_LEVELS level, LPVOID data, FINDEX_SEARCH_OPS search, LPVOID filter, DWORD flags) {
  ++enumeration_calls;
  if (level != FindExInfoStandard || flags) {
    SetLastError(enumeration_failure);
    return INVALID_HANDLE_VALUE;
  }
  return FindFirstFileExW(pattern, level, data, search, filter, flags);
}

std::set<std::wstring, file_ops::PathLess> EnumerateFixture(const std::wstring& pattern, bool fast) {
  std::set<std::wstring, file_ops::PathLess> names;
  WIN32_FIND_DATA data = {};
  const HANDLE find = file_ops::FindFirst(pattern.c_str(), &data, fast);
  if (find == INVALID_HANDLE_VALUE) {
    Check(GetLastError() == ERROR_FILE_NOT_FOUND, "enumeration fixture failed");
    return names;
  }
  do {
    if (!CEFile::IsDots(data.cFileName))
      names.insert(data.cFileName);
  } while (FindNextFile(find, &data));
  const DWORD error = GetLastError();
  FindClose(find);
  Check(error == ERROR_NO_MORE_FILES, "enumeration error mistaken for EOF");
  return names;
}

void TestFastEnumeration() {
  const std::wstring base =
      FixtureDirectory((L"enumeration-" + std::to_wstring(GetCurrentProcessId()) + L"-" + std::to_wstring(GetTickCount())).c_str());
  for (int i = 0; i < 96; ++i)
    WriteFixture(base + L"\\long file name-" + std::to_wstring(i) + L".txt", "fixture");
  WriteFixture(base + L"\\\u4f60\u597d-\u0414\u0430\u043d\u043d\u044b\u0435.txt", "unicode");
  WriteFixture(base + L"\\CASE.bin", "case insensitive lookup");
  const auto standard = EnumerateFixture(base + L"\\*", false);
  Check(standard == EnumerateFixture(base + L"\\*", true) && standard.size() == 98, "fast enumeration changed names/scope");
  Check(EnumerateFixture(base + L"\\*.txt", true).size() == 97 && EnumerateFixture(base + L"\\case.BIN", true).size() == 1 &&
            EnumerateFixture(base + L"\\missing-*", true).empty(),
        "fast enumeration mask/case/empty semantics");
  WIN32_FIND_DATA data = {};
  const DWORD failures[] = {ERROR_INVALID_PARAMETER, ERROR_NOT_SUPPORTED, ERROR_CALL_NOT_IMPLEMENTED, ERROR_INVALID_FUNCTION};
  for (DWORD failure : failures) {
    enumeration_calls = 0;
    enumeration_failure = failure;
    const HANDLE find = file_ops::FindFirst((base + L"\\*").c_str(), &data, true, FallbackEnumeration);
    Check(find != INVALID_HANDLE_VALUE && enumeration_calls == 3, "unsupported enumeration did not fall back to Vista level");
    FindClose(find);
  }
  enumeration_calls = 0;
  enumeration_failure = ERROR_ACCESS_DENIED;
  Check(file_ops::FindFirst((base + L"\\*").c_str(), &data, true, FallbackEnumeration) == INVALID_HANDLE_VALUE &&
            GetLastError() == ERROR_ACCESS_DENIED && enumeration_calls == 1,
        "enumeration hid an access failure");
  const auto start = std::chrono::steady_clock::now();
  const auto first = EnumerateFixture(base + L"\\*", true);
  const auto observed = std::chrono::steady_clock::now();
  for (int i = 0; i < 64; ++i)
    Check(EnumerateFixture(base + L"\\*", false) == first, "standard enumeration benchmark scope");
  const auto ordinary = std::chrono::steady_clock::now();
  for (int i = 0; i < 64; ++i)
    Check(EnumerateFixture(base + L"\\*", true) == first, "fast enumeration benchmark scope");
  const auto fast = std::chrono::steady_clock::now();
  std::cout << "enumeration 98 entries: observed " << std::chrono::duration_cast<std::chrono::microseconds>(observed - start).count()
            << " us; 64 warm standard/fast passes " << std::chrono::duration_cast<std::chrono::microseconds>(ordinary - observed).count()
            << "/" << std::chrono::duration_cast<std::chrono::microseconds>(fast - ordinary).count() << " us\n";
  std::cout << "fast enumeration masks, Unicode/case, unsupported flags/levels and access errors passed\n";
}

void TestCompactManifest() {
  const std::wstring base =
      FixtureDirectory((L"compact-manifest-" + std::to_wstring(GetCurrentProcessId()) + L"-" + std::to_wstring(GetTickCount())).c_str());
  const std::wstring source = base + L"\\source", target = base + L"\\target";
  Check(CEFile::CreateFolder(source.c_str()), "compact manifest source");
  for (int i = 0; i < 160; ++i)
    WriteFixture(source + L"\\file-" + std::to_wstring(i), "fixture");
  ObservedSync sync;
  AddBackupFolder(sync.GetSourceFolders(), source);
  AddBackupFolder(sync.GetDestinationFolders(), target);
  const auto start = std::chrono::steady_clock::now();
  Check(sync.StartAction(nullptr), "compact manifest first copy");
  const auto copied = std::chrono::steady_clock::now();
  Check(sync.StartAction(nullptr), "compact manifest unchanged copy");
  const auto unchanged = std::chrono::steady_clock::now();
  const auto stats = sync.GetScanStatistics();
  Check(stats.record_bytes < sizeof(WIN32_FIND_DATA) && stats.retained_records == 320 && stats.verified_records == 160 &&
            stats.metadata_reads == 480,
        "manifest retained a third tree or lost scan verification");
  std::cout << "manifest record bytes: previous " << sizeof(WIN32_FIND_DATA) + sizeof(BY_HANDLE_FILE_INFORMATION) << ", compact "
            << stats.record_bytes << "; 160-file copy " << std::chrono::duration_cast<std::chrono::milliseconds>(copied - start).count()
            << " ms, unchanged " << std::chrono::duration_cast<std::chrono::milliseconds>(unchanged - copied).count() << " ms\n";
  sync.observe_ = [&](ActionSync::Checkpoint point, const std::wstring&) {
    if (point == ActionSync::Checkpoint::before_prune)
      WriteFixture(source + L"\\file-159", "changed source after copy");
  };
  const FILETIME before = sync.GetTimeOfLastBackup();
  Check(!sync.StartAction(nullptr) && BackupTicks(before) == BackupTicks(sync.GetTimeOfLastBackup()),
        "candidate-free mirror skipped source revalidation");

  const std::wstring sizes = base + L"\\sizes";
  Check(CEFile::CreateFolder(sizes.c_str()), "large size fixture directory");
  const HANDLE file = CreateFile((sizes + L"\\large.bin").c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr);
  Check(file != INVALID_HANDLE_VALUE, "large sparse file fixture");
  DWORD returned = 0;
  LARGE_INTEGER length;
  length.QuadPart = (5ULL << 30) + 17;
  const BOOL sized = DeviceIoControl(file, FSCTL_SET_SPARSE, nullptr, 0, nullptr, 0, &returned, nullptr) &&
                     SetFilePointerEx(file, length, nullptr, FILE_BEGIN) && SetEndOfFile(file);
  CloseHandle(file);
  Check(sized, "large sparse file size");
  WriteFixture(sizes + L"\\small.bin", "abc");
  FilesFolder folder(sizes.c_str());
  ItemsContainer items;
  Check(items.AddFolder(&folder, TRUE) && items.GetFilesSize() == static_cast<DWORD64>(length.QuadPart) + 3 &&
            items.GetMostHighSize() == static_cast<DWORD64>(length.QuadPart),
        "enumerated file sizes lost or truncated");
  std::cout << "compact manifests, candidate-free revalidation and 64-bit file-size estimates passed\n";
}

void BenchmarkManifestContainers() {
  std::vector<std::wstring> keys;
  for (int i = 0; i < 4000; ++i)
    keys.push_back(L"nested\\file-" + std::to_wstring(i));
  file_ops::PathLess less;
  const auto start = std::chrono::steady_clock::now();
  std::map<std::wstring, BY_HANDLE_FILE_INFORMATION, file_ops::PathLess> ordered;
  for (auto i = keys.rbegin(); i != keys.rend(); ++i)
    ordered.emplace(*i, BY_HANDLE_FILE_INFORMATION());
  const auto mapped = std::chrono::steady_clock::now();
  std::vector<std::wstring> sorted(keys);
  std::sort(sorted.begin(), sorted.end(), less);
  const auto contiguous = std::chrono::steady_clock::now();
  volatile size_t consumed = 0;
  for (int pass = 0; pass < 8; ++pass)
    for (const auto& key : keys)
      consumed += ordered.count(key);
  const auto map_lookup = std::chrono::steady_clock::now();
  for (int pass = 0; pass < 8; ++pass)
    for (const auto& key : keys) {
      auto found = std::lower_bound(sorted.begin(), sorted.end(), key, less);
      consumed += found != sorted.end() && !less(key, *found);
    }
  const auto vector_lookup = std::chrono::steady_clock::now();
  Check(consumed == 64000, "manifest container benchmark correctness");
  std::cout << "manifest map/sorted-vector (4000 keys): build "
            << std::chrono::duration_cast<std::chrono::microseconds>(mapped - start).count() << "/"
            << std::chrono::duration_cast<std::chrono::microseconds>(contiguous - mapped).count() << " us, lookup "
            << std::chrono::duration_cast<std::chrono::microseconds>(map_lookup - contiguous).count() << "/"
            << std::chrono::duration_cast<std::chrono::microseconds>(vector_lookup - map_lookup).count() << " us\n";
}

void TestSyncFileOwnership() {
  const std::wstring base =
      FixtureDirectory((L"sync-ownership-" + std::to_wstring(GetCurrentProcessId()) + L"-" + std::to_wstring(GetTickCount())).c_str());
  const FILETIME baseline = BackupTime(132000000000000000ULL);
  for (int scenario = 0; scenario < 4; ++scenario) {
    const std::wstring root = base + L"\\" + std::to_wstring(scenario);
    const std::wstring source = root + L"\\source", target = root + L"\\target";
    Check(CEFile::CreateFolder(source.c_str()) && CEFile::CreateFolder(target.c_str()), "ownership directories");
    WriteFixture(source + L"\\a.txt", "copy this content");
    WriteFixture(source + L"\\z.txt", "source peer must survive");
    WriteFixture(target + L"\\a.txt", "previous target");
    WriteFixture(target + L"\\extra.txt", "retain on failure");
    ObservedSync sync;
    AddBackupFolder(sync.GetSourceFolders(), source);
    AddBackupFolder(sync.GetDestinationFolders(), target);
    sync.SetOptionOnlyNewAndModified(FALSE);
    sync.SetReplaceReadOnly(TRUE);
    SeedBackupProgress(&sync, baseline);
    bool visited = false;
    std::wstring substituted;
    sync.observe_ = [&](ActionSync::Checkpoint point, const std::wstring& path) {
      if (visited) {
        return;
      }
      if ((scenario == 0 && point == ActionSync::Checkpoint::temporary_name) ||
          ((scenario == 1 || scenario == 3) && point == ActionSync::Checkpoint::temporary_copied)) {
        visited = true;
        substituted = path;
        if (scenario == 3) {
          throw std::runtime_error("injected sync interruption");
        }
        if (scenario == 1) {
          Check(DeleteFile(path.c_str()), "replace completed temporary file");
        }
        // Strong directory guards already prevent hard-link insertion on NTFS.
        // Ordinary file creation/deletion remains possible and must also be safe.
        Check(!CreateHardLink(path.c_str(), (source + L"\\z.txt").c_str(), nullptr), "directory guard allowed hardlink insertion");
        WriteFixture(path, "foreign temporary must survive");
      } else if (scenario == 2 && point == ActionSync::Checkpoint::target_opened && path == target + L"\\a.txt") {
        visited = true;
        Check(DeleteFile(path.c_str()), "replace target after opening");
        Check(SetFileAttributes((source + L"\\z.txt").c_str(), FILE_ATTRIBUTE_READONLY), "peer read-only fixture");
        Check(!CreateHardLink(path.c_str(), (source + L"\\z.txt").c_str(), nullptr), "target guard allowed hardlink insertion");
        WriteFixture(path, "foreign target must survive");
        Check(SetFileAttributes(path.c_str(), FILE_ATTRIBUTE_READONLY), "foreign target attributes");
      }
    };
    bool completed = false;
    bool interrupted = false;
    try {
      completed = sync.StartAction(nullptr) != FALSE;
    } catch (const std::runtime_error&) {
      if (scenario != 3) {
        throw;
      }
      interrupted = true;
    }
    Check(visited && !completed && interrupted == (scenario == 3),
          ("substitution/interruption did not fail safely: " + std::to_string(scenario)).c_str());
    Check(ReadFixture(source + L"\\a.txt") == "copy this content" && ReadFixture(source + L"\\z.txt") == "source peer must survive",
          "sync mutated a source through a substituted name");
    Check(ReadFixture(target + L"\\extra.txt") == "retain on failure", "unsafe copy pruned extras");
    CheckUnchangedProgress(&sync, baseline);
    if (scenario == 2) {
      Check(GetFileAttributes((source + L"\\z.txt").c_str()) & FILE_ATTRIBUTE_READONLY,
            "failure restoration changed substituted source attributes");
      Check((GetFileAttributes((target + L"\\a.txt").c_str()) & FILE_ATTRIBUTE_READONLY) &&
                ReadFixture(target + L"\\a.txt") == "foreign target must survive",
            "failure restoration mutated a foreign target");
      Check(SetFileAttributes((source + L"\\z.txt").c_str(), FILE_ATTRIBUTE_NORMAL), "restore fixture attributes");
    } else {
      Check(ReadFixture(target + L"\\a.txt") == "previous target", "unsafe temporary replaced target");
      Check(scenario != 3 || !CEFile::IsExist(substituted.c_str()), "interrupted copy leaked owned temporary");
      Check(scenario == 3 || ReadFixture(substituted) == "foreign temporary must survive", "sync modified an unowned temporary name");
    }
  }
  const std::wstring source = base + L"\\streams-source", target = base + L"\\streams-target";
  Check(CEFile::CreateFolder(source.c_str()), "stream source fixture");
  WriteFixture(source + L"\\data.txt", "ordinary content");
  WriteFixture(source + L"\\empty.txt", "");
  WriteFixture(source + L"\\data.txt:details", "alternate content");
  Check(SetFileAttributes((source + L"\\data.txt").c_str(), FILE_ATTRIBUTE_READONLY), "read-only source fixture");
  ActionSync sync;
  AddBackupFolder(sync.GetSourceFolders(), source);
  AddBackupFolder(sync.GetDestinationFolders(), target);
  Check(sync.StartAction(nullptr) && ReadFixture(target + L"\\data.txt:details") == "alternate content" &&
            ReadFixture(target + L"\\empty.txt").empty() && (GetFileAttributes((target + L"\\data.txt").c_str()) & FILE_ATTRIBUTE_READONLY),
        "owned native copy lost streams or read-only metadata");
  sync.SetReplaceReadOnly(TRUE);
  sync.SetOptionOnlyNewAndModified(FALSE);
  const HANDLE locked =
      CreateFile((target + L"\\data.txt").c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
  Check(locked != INVALID_HANDLE_VALUE, "read-only target lock fixture");
  const BOOL replaced = sync.StartAction(nullptr);
  CloseHandle(locked);
  Check(!replaced && (GetFileAttributes((target + L"\\data.txt").c_str()) & FILE_ATTRIBUTE_READONLY) &&
            ReadFixture(target + L"\\data.txt:details") == "alternate content",
        "failed rename lost original attributes/streams");
  std::cout << "sync temporary/target substitution, exception cleanup, source attributes and alternate streams passed\n";
}

void TestSyncPruningSafety() {
  const std::wstring base =
      FixtureDirectory((L"sync-pruning-" + std::to_wstring(GetCurrentProcessId()) + L"-" + std::to_wstring(GetTickCount())).c_str());
  const FILETIME baseline = BackupTime(132000000000000000ULL);
  for (int scenario = 0; scenario < 11; ++scenario) {
    const std::wstring source = base + L"\\" + std::to_wstring(scenario) + L"\\source";
    const std::wstring target = base + L"\\" + std::to_wstring(scenario) + L"\\target";
    Check(CEFile::CreateFolder(source.c_str()) && CEFile::CreateFolder(target.c_str()), "pruning fixture directories");
    WriteFixture(source + L"\\a.txt", "source data");
    if (scenario == 9) {
      WriteFixture(source + L"\\z.txt", "not yet copied");
    }
    WriteFixture(target + L"\\m-extra.txt", "old target must survive");
    if (scenario == 4 || scenario == 8) {
      Check(CEFile::CreateFolder((target + L"\\z-extra").c_str()), "extra directory fixture");
    } else {
      WriteFixture(target + L"\\z-extra", "old extra");
    }
    ObservedSync sync;
    AddBackupFolder(sync.GetSourceFolders(), source);
    AddBackupFolder(sync.GetDestinationFolders(), target);
    if (scenario == 10) {
      auto* mask = new Filter;
      mask->SetAlias(L"*.tmp");
      static_cast<FilesFolder*>(sync.GetSourceFolders()->GetEntry(0))->GetFilters()->AddEntry(mask);
    }
    SeedBackupProgress(&sync, baseline);
    bool visited = false;
    sync.observe_ = [&](ActionSync::Checkpoint point, const std::wstring& path) {
      if (visited) {
        return;
      }
      if (point == ActionSync::Checkpoint::before_prune && (scenario == 0 || scenario == 1 || scenario == 6 || scenario == 10)) {
        visited = true;
        if (scenario == 0) {
          WriteFixture(source + L"\\z-extra", "new source counterpart");
        } else if (scenario == 1) {
          WriteFixture(source + L"\\a.txt", "source changed after copying");
        } else if (scenario == 6) {
          Check(DeleteFile((source + L"\\a.txt").c_str()), "source replacement after copying");
          WriteFixture(source + L"\\a.txt", "replacement source");
        } else {
          WriteFixture(source + L"\\excluded.tmp", "scope changed during copy");
        }
      } else if (point == ActionSync::Checkpoint::before_delete && path == target + L"\\z-extra" &&
                 (scenario == 2 || scenario == 3 || scenario == 5)) {
        visited = true;
        if (scenario == 2) {
          Check(DeleteFile(path.c_str()), "stale target removal");
          WriteFixture(path, "replacement target must survive");
        } else if (scenario == 3) {
          WriteFixture(source + L"\\z-extra", "source arrived during pruning");
        } else if (scenario == 5) {
          WriteFixture(path, "target modified in place after enumeration");
        }
      } else if (point == ActionSync::Checkpoint::directory_unlocked && scenario == 4) {
        visited = true;
        Check(RemoveDirectory(path.c_str()) && CreateDirectory(path.c_str(), nullptr), "stale target directory replacement");
      } else if ((point == ActionSync::Checkpoint::target_opened && scenario == 7 && path == target + L"\\z-extra") ||
                 (point == ActionSync::Checkpoint::directory_unlocked && scenario == 8)) {
        visited = true;
        WriteFixture(source + L"\\z-extra", "counterpart arrived immediately before deletion");
      } else if (point == ActionSync::Checkpoint::temporary_name && scenario == 9) {
        visited = true;
        WriteFixture(source + L"\\z.txt", "changed before opening the next source file");
      }
    };
    Check(!sync.StartAction(nullptr) && visited, ("stale sync namespace was accepted: " + std::to_string(scenario)).c_str());
    Check(ReadFixture(target + L"\\m-extra.txt") == "old target must survive" && CEFile::IsExist((target + L"\\z-extra").c_str()),
          "stale manifest pruned target data");
    CheckUnchangedProgress(&sync, baseline);
    if (scenario == 2) {
      Check(ReadFixture(target + L"\\z-extra") == "replacement target must survive", "pruning changed substituted target data");
    }
  }
  std::cout << "sync source changes, late counterparts and stale target file/directory deletion passed\n";
  const std::wstring source = base + L"\\hardlink-source", target = base + L"\\hardlink-target";
  Check(CEFile::CreateFolder(source.c_str()) && CEFile::CreateFolder(target.c_str()), "equal metadata hardlink directories");
  WriteFixture(source + L"\\same.txt", "source must remain independent");
  Check(CreateHardLink((target + L"\\same.txt").c_str(), (source + L"\\same.txt").c_str(), nullptr), "same source/target hardlink fixture");
  ActionSync sync;
  AddBackupFolder(sync.GetSourceFolders(), source);
  AddBackupFolder(sync.GetDestinationFolders(), target);
  SeedBackupProgress(&sync, baseline);
  Check(sync.StartAction(nullptr), "equal-metadata target hardlink could not be replaced");
  WriteFixture(target + L"\\same.txt", "subsequent target edit");
  Check(ReadFixture(source + L"\\same.txt") == "source must remain independent", "unchanged fast path retained a source/target hardlink");
}

class CopyLinkCollision {
 public:

  explicit CopyLinkCollision(const std::wstring& referent) : referent_(referent) {
    Check(active == nullptr, "nested copy API collision fixture");
    active = this;
  }

  ~CopyLinkCollision() {
    active = nullptr;
  }

  static BOOL WINAPI Copy(LPCWSTR source, LPCWSTR destination, LPPROGRESS_ROUTINE progress, LPVOID context, LPBOOL cancel, DWORD flags) {
    active->called_ = true;
    active->flags_ = flags;
    return CopyFileExW(source, flags & COPY_FILE_COPY_SYMLINK ? destination : active->referent_.c_str(), progress, context, cancel, flags);
  }

  std::wstring referent_;
  DWORD flags_ = 0;
  bool called_ = false;

 private:

  static CopyLinkCollision* active;
};

CopyLinkCollision* CopyLinkCollision::active = nullptr;

void TestExclusiveNativeCopy() {
  const std::wstring base =
      FixtureDirectory((L"exclusive-copy-" + std::to_wstring(GetCurrentProcessId()) + L"-" + std::to_wstring(GetTickCount())).c_str());
  const std::wstring source_root = base + L"\\source", target_root = base + L"\\target";
  Check(CEFile::CreateFolder(source_root.c_str()) && CEFile::CreateFolder(target_root.c_str()), "exclusive copy folders");
  const std::wstring source = source_root + L"\\payload.txt";
  WriteFixture(source, "authoritative payload");
  for (int scenario = 0; scenario < 4; ++scenario) {
    const bool existed = scenario >= 2, allow_decrypted = scenario % 2 != 0;
    // Redirecting a dangling temporary into the source tree must not create it.
    const std::wstring referent = source_root + L"\\unrequested-" + std::to_wstring(scenario);
    const std::wstring target = target_root + L"\\output-" + std::to_wstring(scenario);
    WriteFixture(target, "last backup");
    if (existed)
      WriteFixture(referent, "outside target must survive");
    std::wstring foreign;
    {
      file_ops::Operation operation(nullptr);
      Check(static_cast<bool>(operation), "exclusive copy operation");
      ItemRoot guards;
      Check(guards.LockDirectory(source_root.c_str()) && guards.LockDirectory(target_root.c_str()), "exclusive copy guards");
      const file_ops::Observer observe = [&](file_ops::Checkpoint point, const std::wstring& path) {
        if (point == file_ops::Checkpoint::temporary_name) {
          foreign = path;
          WriteFixture(path, "foreign name must survive");
        }
      };
      CopyLinkCollision collision(referent);
      Check(!file_ops::CopyRegular(
                source, target, nullptr, FALSE, FALSE, &guards, observe, false, false, allow_decrypted, CopyLinkCollision::Copy),
            "foreign temporary collision unexpectedly succeeded");
      Check(collision.called_ && ((collision.flags_ & COPY_FILE_ALLOW_DECRYPTED_DESTINATION) != 0) == allow_decrypted &&
                !(collision.flags_ & COPY_FILE_OPEN_SOURCE_FOR_WRITE),
            "exclusive copy changed EFS policy or requested source writes");
      const auto failure = file_ops::GetFailureDiagnostic();
      Check(failure.stage && wcscmp(failure.stage, L"native_copy_or_flush") == 0 &&
                (failure.error == ERROR_FILE_EXISTS || failure.error == ERROR_ALREADY_EXISTS),
            "temporary collision lost the native error");
    }
    Check(!foreign.empty() && ReadFixture(foreign) == "foreign name must survive" && ReadFixture(target) == "last backup" &&
              ReadFixture(source) == "authoritative payload",
          "temporary collision changed source, previous backup or foreign name");
    if (existed)
      Check(ReadFixture(referent) == "outside target must survive", "copy changed a foreign referent");
    else
      Check(GetFileAttributes(referent.c_str()) == INVALID_FILE_ATTRIBUTES, "copy created a dangling temporary's source-side referent");
    Check(DeleteFile(foreign.c_str()), "foreign collision fixture cleanup");
  }

  {
    ItemRoot guards;
    Check(guards.LockDirectory(source_root.c_str()) && guards.LockDirectory(target_root.c_str()), "ordinary exclusive copy guards");
    const std::wstring target = target_root + L"\\ordinary.txt";
    Check(file_ops::CopyRegular(source, target, nullptr, FALSE, FALSE, &guards, file_ops::Observer(), false, false, false) &&
              ReadFixture(target) == "authoritative payload",
          "exclusive copy flags rejected an ordinary file");
    std::wstring foreign;
    const file_ops::Observer observe = [&](file_ops::Checkpoint point, const std::wstring& path) {
      if (point == file_ops::Checkpoint::temporary_name) {
        foreign = path;
        WriteFixture(path, "ordinary collision must survive");
      }
    };
    Check(!file_ops::CopyRegular(source, target, nullptr, FALSE, FALSE, &guards, observe) &&
              ReadFixture(foreign) == "ordinary collision must survive" && ReadFixture(target) == "authoritative payload",
          "native ordinary collision damaged an existing name");
    Check(DeleteFile(foreign.c_str()), "ordinary collision cleanup");
  }

  const std::wstring sync_source = base + L"\\sync-source", sync_target = base + L"\\sync-target";
  Check(CEFile::CreateFolder(sync_source.c_str()) && CEFile::CreateFolder(sync_target.c_str()), "collision sync folders");
  WriteFixture(sync_source + L"\\a.txt", "new first input");
  WriteFixture(sync_source + L"\\z.txt", "new later input");
  WriteFixture(sync_target + L"\\a.txt", "old first backup");
  WriteFixture(sync_target + L"\\z.txt", "old later backup");
  WriteFixture(sync_target + L"\\extra.txt", "do not prune");
  ObservedSync sync;
  AddBackupFolder(sync.GetSourceFolders(), sync_source);
  AddBackupFolder(sync.GetDestinationFolders(), sync_target);
  int attempts = 0;
  std::wstring collision_name;
  sync.observe_ = [&](file_ops::Checkpoint point, const std::wstring& path) {
    if (point == file_ops::Checkpoint::temporary_name) {
      ++attempts;
      if (collision_name.empty()) {
        collision_name = path;
        WriteFixture(path, "foreign sync name");
      }
    }
  };
  Check(!sync.StartAction(nullptr) && attempts == 1 && ReadFixture(sync_target + L"\\a.txt") == "old first backup" &&
            ReadFixture(sync_target + L"\\z.txt") == "old later backup" && ReadFixture(sync_target + L"\\extra.txt") == "do not prune" &&
            ReadFixture(sync_source + L"\\a.txt") == "new first input" && ReadFixture(sync_source + L"\\z.txt") == "new later input" &&
            ReadFixture(collision_name) == "foreign sync name",
        "sync continued copying/pruning after a temporary collision");
  Check(DeleteFile(collision_name.c_str()), "sync collision cleanup");
  CheckNoOwnedTemporaries(sync_target);

  const std::wstring probe = base + L"\\privilege-probe";
  if (CreateSymbolicLink(probe.c_str(), source.c_str(), 0)) {
    Check(DeleteFile(probe.c_str()), "symbolic-link privilege probe cleanup");
    for (int existed = 0; existed < 2; ++existed) {
      const std::wstring referent = source_root + L"\\native-referent-" + std::to_wstring(existed);
      const std::wstring target = target_root + L"\\native-output-" + std::to_wstring(existed);
      if (existed)
        WriteFixture(referent, "native referent must survive");
      WriteFixture(target, "last native backup");
      std::wstring link;
      {
        ItemRoot guards;
        Check(guards.LockDirectory(source_root.c_str()) && guards.LockDirectory(target_root.c_str()), "native collision guards");
        const file_ops::Observer observe = [&](file_ops::Checkpoint point, const std::wstring& path) {
          if (point == file_ops::Checkpoint::temporary_name) {
            Check(CreateSymbolicLink(path.c_str(), referent.c_str(), 0) != FALSE, "native temporary link creation");
            link = path;
          }
        };
        Check(!file_ops::CopyRegular(source, target, nullptr, FALSE, FALSE, &guards, observe), "native temporary link collision succeeded");
      }
      BY_HANDLE_FILE_INFORMATION info = {};
      Check(!link.empty() && file_ops::ReadIdentity(link, &info, true) && (info.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT),
            "native collision removed or replaced the foreign link");
      Check(ReadFixture(target) == "last native backup" && ReadFixture(source) == "authoritative payload", "native collision changed data");
      if (existed)
        Check(ReadFixture(referent) == "native referent must survive", "native collision changed its referent");
      else
        Check(GetFileAttributes(referent.c_str()) == INVALID_FILE_ATTRIBUTES, "native collision created its missing referent");
      Check(DeleteFile(link.c_str()), "native collision link cleanup");
    }
    std::cout << "native existing and dangling temporary symbolic-link collisions passed\n";
  } else {
    const DWORD error = GetLastError();
    Check(error == ERROR_PRIVILEGE_NOT_HELD, "unexpected symbolic-link fixture error");
    std::cout << "native temporary symbolic-link cases skipped: privilege unavailable (win32 " << error << ")\n";
  }
  CheckNoOwnedTemporaries(target_root);
  std::cout << "exclusive native copy, ordinary collisions and documented link-resolution/EFS policy cases passed\n";
}

DWORD rename_api_error = ERROR_SUCCESS, legacy_rename_error = ERROR_SUCCESS;
int rename_api_calls = 0;
Job* cancel_rename_job = nullptr;

BOOL WINAPI FixtureRename(HANDLE, FILE_INFO_BY_HANDLE_CLASS kind, LPVOID data, DWORD size) {
  auto* rename = static_cast<FILE_RENAME_INFO*>(data);
  Check(size >= sizeof(FILE_RENAME_INFO) && rename->RootDirectory == nullptr, "rename API buffer contract");
  ++rename_api_calls;
  if (kind == FileRenameInfoEx) {
    Check(rename_api_calls == 1 && rename->Flags == (FILE_RENAME_FLAG_REPLACE_IF_EXISTS | FILE_RENAME_FLAG_POSIX_SEMANTICS),
          "modern rename flags changed source/read-only policy");
    if (cancel_rename_job)
      cancel_rename_job->RequestCancel();
    SetLastError(rename_api_error);
    return rename_api_error == ERROR_SUCCESS;
  }
  Check(kind == FileRenameInfo && rename_api_calls == 2 && rename->Flags == 1, "legacy fallback buffer was not reset");
  SetLastError(legacy_rename_error);
  return legacy_rename_error == ERROR_SUCCESS;
}

void TestRenameApiContracts() {
  const DWORD errors[] = {ERROR_SUCCESS,
                          ERROR_INVALID_PARAMETER,
                          ERROR_NOT_SUPPORTED,
                          ERROR_INVALID_FUNCTION,
                          ERROR_CALL_NOT_IMPLEMENTED,
                          ERROR_ACCESS_DENIED,
                          ERROR_SHARING_VIOLATION,
                          ERROR_CANCELLED,
                          ERROR_DISK_FULL};
  for (DWORD error : errors) {
    FILE_RENAME_INFO rename = {};
    rename_api_error = error;
    legacy_rename_error = ERROR_SUCCESS;
    rename_api_calls = 0;
    const bool fallback = error == ERROR_INVALID_PARAMETER || error == ERROR_NOT_SUPPORTED || error == ERROR_INVALID_FUNCTION ||
                          error == ERROR_CALL_NOT_IMPLEMENTED;
    const bool result = file_ops::RenameOutput(INVALID_HANDLE_VALUE, &rename, sizeof(rename), FixtureRename);
    Check(result == (error == ERROR_SUCCESS || fallback) && rename_api_calls == (fallback ? 2 : 1), "rename retried a real failure");
    if (!result)
      Check(GetLastError() == error, "rename lost original native error");
    if (fallback) {
      rename_api_calls = 0;
      legacy_rename_error = ERROR_WRITE_FAULT;
      Check(!file_ops::RenameOutput(INVALID_HANDLE_VALUE, &rename, sizeof(rename), FixtureRename) && rename_api_calls == 2 &&
                GetLastError() == ERROR_WRITE_FAULT,
            "rename fallback hid a legacy failure");
    }
  }
  {
    Job job;
    file_ops::Operation operation(&job);
    Check(static_cast<bool>(operation), "rename cancellation lease");
    FILE_RENAME_INFO rename = {};
    rename_api_error = ERROR_NOT_SUPPORTED;
    rename_api_calls = 0;
    cancel_rename_job = &job;
    const bool result = file_ops::RenameOutput(INVALID_HANDLE_VALUE, &rename, sizeof(rename), FixtureRename);
    cancel_rename_job = nullptr;
    Check(!result && rename_api_calls == 1 && GetLastError() == ERROR_CANCELLED, "cancelled rename attempted legacy fallback");
  }
  std::cout << "modern rename flags, unsupported-only fallback, native errors and cancellation passed\n";
}

int disposition_calls = 0;
DWORD disposition_error = ERROR_SUCCESS, legacy_disposition_error = ERROR_SUCCESS;

BOOL WINAPI FixtureDisposition(HANDLE, FILE_INFO_BY_HANDLE_CLASS kind, LPVOID data, DWORD size) {
  ++disposition_calls;
  if (kind == FileDispositionInfoEx) {
    const auto* disposition = static_cast<FILE_DISPOSITION_INFO_EX*>(data);
    Check(disposition_calls == 1 && size == sizeof(*disposition) &&
              disposition->Flags == (FILE_DISPOSITION_FLAG_DELETE | FILE_DISPOSITION_FLAG_POSIX_SEMANTICS),
          "modern disposition bypassed read-only policy or changed flags");
    SetLastError(disposition_error);
    return disposition_error == ERROR_SUCCESS;
  }
  Check(kind == FileDispositionInfo && disposition_calls == 2 && size == sizeof(FILE_DISPOSITION_INFO) &&
            static_cast<FILE_DISPOSITION_INFO*>(data)->DeleteFile,
        "legacy disposition fallback contract");
  SetLastError(legacy_disposition_error);
  return legacy_disposition_error == ERROR_SUCCESS;
}

void TestDispositionApiContracts() {
  const DWORD errors[] = {ERROR_SUCCESS,
                          ERROR_INVALID_PARAMETER,
                          ERROR_NOT_SUPPORTED,
                          ERROR_INVALID_FUNCTION,
                          ERROR_CALL_NOT_IMPLEMENTED,
                          ERROR_ACCESS_DENIED,
                          ERROR_SHARING_VIOLATION,
                          ERROR_CANCELLED,
                          ERROR_DISK_FULL};
  for (DWORD error : errors) {
    disposition_error = error;
    legacy_disposition_error = ERROR_SUCCESS;
    disposition_calls = 0;
    const bool fallback = error == ERROR_INVALID_PARAMETER || error == ERROR_NOT_SUPPORTED || error == ERROR_INVALID_FUNCTION ||
                          error == ERROR_CALL_NOT_IMPLEMENTED;
    Check(file_ops::DeleteOpened(INVALID_HANDLE_VALUE, FixtureDisposition) == (error == ERROR_SUCCESS || fallback) &&
              disposition_calls == (fallback ? 2 : 1),
          "disposition retried an access/sharing failure");
    if (error != ERROR_SUCCESS && !fallback)
      Check(GetLastError() == error, "disposition lost native error");
    if (fallback) {
      disposition_calls = 0;
      legacy_disposition_error = ERROR_WRITE_FAULT;
      Check(!file_ops::DeleteOpened(INVALID_HANDLE_VALUE, FixtureDisposition) && disposition_calls == 2 &&
                GetLastError() == ERROR_WRITE_FAULT,
            "disposition fallback hid a native failure");
    }
  }
  Job job;
  file_ops::Operation operation(&job);
  Check(static_cast<bool>(operation), "cleanup cancellation lease");
  job.RequestCancel();
  disposition_error = ERROR_NOT_SUPPORTED;
  legacy_disposition_error = ERROR_SUCCESS;
  disposition_calls = 0;
  Check(file_ops::DeleteOpened(INVALID_HANDLE_VALUE, FixtureDisposition) && disposition_calls == 2,
        "job cancellation prevented owned temporary cleanup");
  std::cout << "POSIX disposition, unsupported-only fallback, preserved errors and cancellation cleanup passed\n";
}

class MappedReader {
 public:

  explicit MappedReader(const std::wstring& path)
      : file_(CreateFile(path.c_str(),
                         GENERIC_READ,
                         FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                         nullptr,
                         OPEN_EXISTING,
                         FILE_FLAG_OPEN_REPARSE_POINT,
                         nullptr)) {
    Check(file_.get() != INVALID_HANDLE_VALUE, "delete-shared reader open");
    mapping_ = CreateFileMapping(file_.get(), nullptr, PAGE_READONLY, 0, 0, nullptr);
    Check(mapping_ != nullptr, "delete-shared reader mapping");
    view_ = MapViewOfFile(mapping_, FILE_MAP_READ, 0, 0, 0);
    if (!view_)
      CloseHandle(mapping_);
    Check(view_ != nullptr, "delete-shared reader view");
  }

  ~MappedReader() {
    UnmapViewOfFile(view_);
    CloseHandle(mapping_);
  }

  void CheckBytes(const char* contents) const {
    Check(memcmp(view_, contents, strlen(contents)) == 0, "published replacement changed an existing reader's data");
  }

 private:

  file_ops::FileHandle file_;
  HANDLE mapping_ = nullptr;
  const void* view_ = nullptr;
};

void TestSharedReaderPublication() {
  const std::wstring base =
      FixtureDirectory((L"shared-reader-" + std::to_wstring(GetCurrentProcessId()) + L"-" + std::to_wstring(GetTickCount())).c_str());
  for (int kind = 0; kind < 4; ++kind) {
    if (kind == 2)
      continue;
    const std::wstring root = base + L"\\" + std::to_wstring(kind), from = root + L"\\source", to = root + L"\\target";
    Check(CEFile::CreateFolder(from.c_str()) && CEFile::CreateFolder(to.c_str()), "shared-reader fixture folders");
    const std::wstring input = from + L"\\file.txt", target = to + (kind == 2 ? L"\\schedules.json" : L"\\file.txt");
    WriteFixture(input, "authoritative input");
    WriteFixture(target, "previous reader bytes");
    if (kind == 1)
      Check(SetFileAttributes(target.c_str(), FILE_ATTRIBUTE_READONLY), "shared-reader readonly target");
    MappedReader reader(target);
    if (kind < 2) {
      ActionCopy copy;
      ActionSync sync;
      sync.SetReplaceReadOnly(TRUE);
      ActionCopy* action = kind == 0 ? &copy : static_cast<ActionCopy*>(&sync);
      AddBackupFolder(action->GetSourceFolders(), from);
      AddBackupFolder(action->GetDestinationFolders(), to);
      Check(action->StartAction(nullptr) && ReadFixture(target) == "authoritative input", "shared reader blocked Copy/Sync publication");
    } else {
      FaultArchive archive;
      ItemRoot guards;
      Check(guards.LockDirectory(to.c_str()) && archive.AddFileToArchive(L"file.txt", input.c_str()), "shared-reader archive guard/source");
      archive.SetDestinationGuard(&guards);
      Check(archive.CloseArhive(target.c_str()) && ReadFixture(target) == "FAKE archive fixture",
            "shared reader blocked archive publication");
    }
    reader.CheckBytes("previous reader bytes");
    Check(ReadFixture(input) == "authoritative input", "shared-reader publication modified source");
    CheckNoOwnedTemporaries(to);
  }
  std::cout << "delete-shared mapped readers retain old bytes during Copy/readonly Sync/archive publication passed\n";
}

void TestInterruptedCopyCleanup() {
  const std::wstring base =
      FixtureDirectory((L"reader-cleanup-" + std::to_wstring(GetCurrentProcessId()) + L"-" + std::to_wstring(GetTickCount())).c_str());
  for (int fault = 0; fault < 3; ++fault) {
    const std::wstring root = base + L"\\" + std::to_wstring(fault), from = root + L"\\source", to = root + L"\\target";
    Check(CEFile::CreateFolder(from.c_str()) && CEFile::CreateFolder(to.c_str()), "interrupted reader fixture folders");
    WriteFixture(from + L"\\file.txt", "authoritative input");
    WriteFixture(to + L"\\file.txt", "old output");
    WriteFixture(to + L"\\extra.txt", "must survive failed run");
    if (fault == 0)
      Check(SetFileAttributes((to + L"\\file.txt").c_str(), FILE_ATTRIBUTE_READONLY), "interrupted readonly target");
    std::unique_ptr<MappedReader> reader;
    std::wstring temporary;
    ObservedSync sync;
    AddBackupFolder(sync.GetSourceFolders(), from);
    AddBackupFolder(sync.GetDestinationFolders(), to);
    {
      Job job;
      sync.observe_ = [&](file_ops::Checkpoint point, const std::wstring& path) {
        if (point == file_ops::Checkpoint::temporary_copied) {
          temporary = path;
          reader.reset(new MappedReader(path));
          if (fault == 1)
            job.RequestCancel();
          if (fault == 2)
            throw std::runtime_error("injected interruption with open temporary reader");
        }
      };
      bool completed = false, threw = false;
      try {
        completed = sync.StartAction(&job) != FALSE;
      } catch (const std::runtime_error&) {
        threw = true;
      }
      Check(!completed && threw == (fault == 2), "interrupted copy with reader did not fail safely");
    }
    Check(reader && !temporary.empty() && GetFileAttributes(temporary.c_str()) == INVALID_FILE_ATTRIBUTES,
          "failed copy left its temporary visible while a mapped reader was open");
    CheckNoOwnedTemporaries(to);
    reader->CheckBytes("authoritative input");
    Check(ReadFixture(to + L"\\file.txt") == "old output" && ReadFixture(to + L"\\extra.txt") == "must survive failed run",
          "interrupted copy changed old output or pruned extras");
    sync.observe_ = file_ops::Observer();
    sync.SetReplaceReadOnly(TRUE);
    Check(sync.StartAction(nullptr) && ReadFixture(to + L"\\file.txt") == "authoritative input" &&
              GetFileAttributes((to + L"\\extra.txt").c_str()) == INVALID_FILE_ATTRIBUTES,
          "immediate Sync retry failed while an unlinked temporary reader remained open");
    reader->CheckBytes("authoritative input");
    Check(ReadFixture(from + L"\\file.txt") == "authoritative input", "reader cleanup/retry modified source");
  }
  {
    const std::wstring target = base + L"\\staged.json";
    std::unique_ptr<MappedReader> reader;
    std::wstring temporary;
    {
      file_ops::StagedFile output;
      Check(output.Create(target), "staged reader cleanup creation");
      DWORD written = 0;
      Check(WriteFile(output.get(), "staged payload", 14, &written, nullptr) && written == 14 && output.Flush(),
            "staged reader cleanup data");
      temporary = output.path();
      reader.reset(new MappedReader(temporary));
    }
    Check(GetFileAttributes(temporary.c_str()) == INVALID_FILE_ATTRIBUTES && GetFileAttributes(target.c_str()) == INVALID_FILE_ATTRIBUTES,
          "generated output cleanup retained a mapped temporary name");
    reader->CheckBytes("staged payload");
  }
  std::cout << "readonly/cancelled/interrupted Sync retry and staged cleanup unlink temporaries while readers retain bytes passed\n";
}

void TestCommittedPublication() {
  const std::wstring base =
      FixtureDirectory((L"committed-output-" + std::to_wstring(GetCurrentProcessId()) + L"-" + std::to_wstring(GetTickCount())).c_str());
  const size_t initial_guards = file_ops::GetResourceUsage().directory_handles;
  // Successful publication, failed re-locking, cancellation/exception after
  // commit, and cancellation before commit, with and without an old target.
  for (int scenario = 0; scenario < 10; ++scenario) {
    const int fault = scenario % 5;
    const bool existed = scenario >= 5;
    const std::wstring directory = base + L"\\" + std::to_wstring(scenario);
    Check(CEFile::CreateFolder(directory.c_str()), "committed output directory");
    const std::wstring target = directory + L"\\output.json";
    if (existed) {
      WriteFixture(target, "old output");
      Check(SetFileAttributes(target.c_str(), FILE_ATTRIBUTE_READONLY | FILE_ATTRIBUTE_HIDDEN), "old output attributes");
    }
    bool success = false, threw = false;
    {
      Job job;
      file_ops::Operation operation(&job);
      Check(static_cast<bool>(operation), "committed output lease");
      ItemRoot guards;
      Check(guards.LockDirectory(directory.c_str()), "committed output guard");
      file_ops::StagedFile output;
      Check(output.Create(target), "committed output creation");
      const char contents[] = "new output";
      DWORD written = 0;
      Check(WriteFile(output.get(), contents, sizeof(contents) - 1, &written, nullptr) && written == sizeof(contents) - 1 && output.Flush(),
            "committed output write");
      std::unique_ptr<file_ops::DirectoryBudget> budget;
      const file_ops::Observer observe = [&](file_ops::Checkpoint point, const std::wstring&) {
        if (point != file_ops::Checkpoint::output_published)
          return;
        if (fault == 1)
          budget.reset(new file_ops::DirectoryBudget(0));
        if (fault == 2)
          job.RequestCancel();
        if (fault == 3)
          throw std::runtime_error("injected post-commit exception");
      };
      if (fault == 4)
        job.RequestCancel();
      try {
        success = output.Publish(target, &guards, TRUE, observe);
      } catch (const std::runtime_error&) {
        threw = true;
      }
      Check(success == (fault == 0) && threw == (fault == 3), "committed output failure classification");
      if (fault == 1 || fault == 2) {
        const auto failure = file_ops::GetFailureDiagnostic();
        Check(failure.stage && wcscmp(failure.stage, L"rename_parent_relock") == 0 &&
                  failure.error == static_cast<DWORD>(fault == 1 ? ERROR_NOT_ENOUGH_QUOTA : ERROR_CANCELLED),
              "committed output lost re-lock diagnostic");
      }
    }
    if (fault == 4 && !existed) {
      Check(GetFileAttributes(target.c_str()) == INVALID_FILE_ATTRIBUTES, "pre-commit cancellation created a target");
    } else {
      Check(ReadFixture(target) == (fault == 4 ? "old output" : "new output"), "cleanup deleted or changed committed output");
      if (fault == 4)
        Check((GetFileAttributes(target.c_str()) & (FILE_ATTRIBUTE_READONLY | FILE_ATTRIBUTE_HIDDEN)) ==
                  (FILE_ATTRIBUTE_READONLY | FILE_ATTRIBUTE_HIDDEN),
              "pre-commit failure changed previous attributes");
    }
    CheckNoOwnedTemporaries(directory);
  }

  const std::wstring archive_root = base + L"\\archive";
  Check(CEFile::CreateFolder(archive_root.c_str()), "post-commit archive directory");
  const std::wstring source = archive_root + L"\\source.txt", target = archive_root + L"\\output.7z";
  WriteFixture(source, "original input");
  WriteFixture(target, "old archive");
  {
    FaultArchive archive;
    Check(archive.AddFileToArchive(L"source.txt", source.c_str()), "post-commit archive source");
    ItemRoot guards;
    Check(guards.LockDirectory(archive_root.c_str()), "post-commit archive guard");
    archive.SetDestinationGuard(&guards);
    std::unique_ptr<file_ops::DirectoryBudget> budget;
    archive.observe_ = [&](file_ops::Checkpoint point, const std::wstring&) {
      if (point == file_ops::Checkpoint::output_published)
        budget.reset(new file_ops::DirectoryBudget(0));
    };
    Check(!archive.CloseArhive(target.c_str()), "post-commit archive failure reported success");
  }
  Check(ReadFixture(target) == "FAKE archive fixture" && ReadFixture(source) == "original input", "post-commit archive cleanup lost data");
  CheckNoOwnedTemporaries(archive_root);

  for (int sync = 0; sync < 2; ++sync) {
    const std::wstring root = base + (sync ? L"\\sync" : L"\\copy");
    const std::wstring from = root + L"\\source", to = root + L"\\target";
    Check(CEFile::CreateFolder(from.c_str()) && CEFile::CreateFolder(to.c_str()), "post-commit action folders");
    WriteFixture(from + L"\\file.txt", "authoritative input");
    WriteFixture(from + L"\\z.txt", "later authoritative input");
    WriteFixture(to + L"\\file.txt", "old backup");
    WriteFixture(to + L"\\z.txt", "later old backup");
    WriteFixture(to + L"\\extra.txt", "must not prune after failure");
    std::unique_ptr<file_ops::DirectoryBudget> budget;
    std::wstring committed;
    const file_ops::Observer observe = [&](file_ops::Checkpoint point, const std::wstring& path) {
      if (point == file_ops::Checkpoint::output_published && committed.empty()) {
        committed = path;
        budget.reset(new file_ops::DirectoryBudget(0));
      }
    };
    ObservedCopy copy;
    ObservedSync mirror;
    ActionCopy* action = sync ? static_cast<ActionCopy*>(&mirror) : &copy;
    copy.observe_ = observe;
    mirror.observe_ = observe;
    AddBackupFolder(action->GetSourceFolders(), from);
    AddBackupFolder(action->GetDestinationFolders(), to);
    Check(!action->StartAction(nullptr), "post-commit action failure reported success");
    budget.reset();
    Check(!committed.empty() &&
              ReadFixture(to + L"\\file.txt") == (committed == to + L"\\file.txt" ? "authoritative input" : "old backup") &&
              ReadFixture(from + L"\\file.txt") == "authoritative input" &&
              ReadFixture(to + L"\\z.txt") == (committed == to + L"\\z.txt" ? "later authoritative input" : "later old backup") &&
              ReadFixture(from + L"\\z.txt") == "later authoritative input" &&
              ReadFixture(to + L"\\extra.txt") == "must not prune after failure",
          "post-commit action changed source, lost output or continued copying/pruning");
    CheckNoOwnedTemporaries(to);
  }
  const auto usage = file_ops::GetResourceUsage();
  Check(usage.directory_handles == initial_guards && usage.copy_stream_handles == 0, "post-commit failure leaked guards or copy streams");
  std::cout << "committed output survives re-lock failure, cancellation and exceptions; staged/archive/Copy/Sync fail safely passed\n";
}

void TestSafeTraversal() {
  const std::wstring base = FixtureDirectory(L"traversal");
  const std::wstring source = base + L"\\source";
  const std::wstring child = source + L"\\child";
  const std::wstring external = base + L"\\external";
  Check(CreateDirectory(source.c_str(), nullptr) || GetLastError() == ERROR_ALREADY_EXISTS, "source fixture");
  Check(CreateDirectory(child.c_str(), nullptr) || GetLastError() == ERROR_ALREADY_EXISTS, "child fixture");
  Check(CreateDirectory(external.c_str(), nullptr) || GetLastError() == ERROR_ALREADY_EXISTS, "external fixture");
  WriteFixture(source + L"\\file.txt", "source");
  WriteFixture(child + L"\\child.txt", "child");
  WriteFixture(external + L"\\keep.txt", "outside selected tree");
  const std::wstring cycle = source + L"\\cycle";
  const std::wstring junction = source + L"\\external";
  CreateJunction(cycle, source);
  CreateJunction(junction, external);
  FilesFolder folder(source.c_str());
  folder.SetContent(TRUE);
  {
    ItemsContainer items;
    Check(items.AddFolder(&folder) && items.GetTypesCount(TYPE_ITEM_FILE) == 2 && items.GetTypesCount(TYPE_ITEM_FOLDER) == 1,
          "traversal followed junction cycle or external target");
    Check(!MoveFileEx(child.c_str(), (source + L"\\renamed").c_str(), 0), "enumerated directory was replaceable");
    const HANDLE writable = CreateFile(child.c_str(),
                                       GENERIC_WRITE,
                                       FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                                       nullptr,
                                       OPEN_EXISTING,
                                       FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OPEN_REPARSE_POINT,
                                       nullptr);
    if (writable != INVALID_HANDLE_VALUE) {
      CloseHandle(writable);
    }
    Check(writable == INVALID_HANDLE_VALUE, "enumerated directory could be converted to a reparse point");
  }
  FilesFolder selected_link(junction.c_str());
  ItemsContainer linked;
  Check(!linked.AddFolder(&selected_link), "selected root junction accepted");
  FilesFolder beneath_link((junction + L"\\keep.txt").c_str());
  ItemsContainer beneath;
  Check(!beneath.AddFolder(&beneath_link), "selected path through junction ancestor accepted");
  ActionDelete remove;
  FilesFolder* delete_folder = new FilesFolder(source.c_str());
  delete_folder->SetContent(TRUE);
  remove.GetSourceFolders()->AddEntry(delete_folder);
  Check(remove.StartAction(nullptr), "safe regular-tree delete failed");
  Check(ReadFixture(external + L"\\keep.txt") == "outside selected tree", "delete escaped selected tree");
  Check(GetFileAttributes((source + L"\\file.txt").c_str()) == INVALID_FILE_ATTRIBUTES &&
            GetFileAttributes(child.c_str()) == INVALID_FILE_ATTRIBUTES,
        "regular descendants not deleted");
  // Remove only the junction objects. Both targets are disposable test folders.
  Check(RemoveDirectory(cycle.c_str()) && RemoveDirectory(junction.c_str()), "junction fixture cleanup");
  std::cout << "junction cycles, external/root/ancestor links, directory mutation guards and bounded delete passed\n";
}

void TestArchiveIsolation() {
  const std::wstring base = FixtureDirectory(L"archive-isolation");
  const std::wstring source = base + L"\\source";
  const std::wstring first = base + L"\\first";
  const std::wstring second = base + L"\\second";
  Check(CEFile::CreateFolder(source.c_str()), "archive isolation source");
  WriteFixture(source + L"\\one.txt", "first file");
  WriteFixture(source + L"\\two.txt", "second file");
  ControlledArchive action;
  action.SetInfo(L"isolated");
  AddBackupFolder(action.GetSourceFolders(), source);
  AddBackupFolder(action.GetDestinationFolders(), first);
  AddBackupFolder(action.GetDestinationFolders(), second);
  Check(action.StartAction(nullptr) && action.destination_counts_ == std::vector<int>({2, 2}), "archive source sets accumulated");
  Check(action.StartAction(nullptr) && action.destination_counts_ == std::vector<int>({2, 2, 2, 2}), "archive state persisted across runs");

  const std::wstring output = base + L"\\existing.7z";
  const std::string original = "preserve existing archive";
  WriteFixture(output, original);
  CE7Zip archive;
  Check(!archive.CloseArhive(output.c_str(), (base + L"\\absent.dll").c_str()), "missing archive library succeeded");
  Check(ReadFixture(output) == original, "missing DLL changed existing archive");
  wchar_t system_directory[MAX_PATH] = {};
  Check(GetSystemDirectory(system_directory, MAX_PATH) > 0, "system DLL path");
  const std::wstring without_export = std::wstring(system_directory) + L"\\kernel32.dll";
  Check(!archive.CloseArhive(output.c_str(), without_export.c_str()), "missing CreateObject succeeded");
  Check(ReadFixture(output) == original, "missing export changed existing archive");
  for (int scenario = 0; scenario < 4; ++scenario) {
    ControlledArchive unsafe;
    unsafe.SetInfo(L"unsafe");
    AddBackupFolder(unsafe.GetSourceFolders(), source);
    const std::wstring safe = base + L"\\preflight-" + std::to_wstring(GetCurrentProcessId()) + L"-" + std::to_wstring(scenario);
    AddBackupFolder(unsafe.GetDestinationFolders(), safe);
    std::wstring overlap = scenario == 0 ? source : scenario == 1 ? source + L"\\nested-output" : base;
    if (scenario == 3) {
      overlap = base + L"\\linked-output";
      CreateJunction(overlap, second);
    }
    AddBackupFolder(unsafe.GetDestinationFolders(), overlap);
    Check(!unsafe.StartAction(nullptr) && unsafe.destination_counts_.empty() && !CEFile::IsExist(safe.c_str()),
          "archive mutated a destination before rejecting overlap or junction");
    Check(ReadFixture(source + L"\\one.txt") == "first file" && ReadFixture(source + L"\\two.txt") == "second file",
          "archive destination preflight changed source bytes");
    if (scenario == 3) {
      Check(RemoveDirectory(overlap.c_str()), "archive junction fixture cleanup");
    }
  }
  std::cout << "isolated archive destinations/runs and missing DLL/export preservation passed\n";
}

void TestBackupResults() {
  const std::wstring base = FixtureDirectory(L"backup-results");
  const std::wstring source = base + L"\\source";
  const std::wstring destination = base + L"\\destination";
  Check(CEFile::CreateFolder(source.c_str()) && CEFile::CreateFolder(destination.c_str()), "backup fixture directories");
  WriteFixture(source + L"\\good.txt", "good backup data");
  WriteFixture(source + L"\\locked.txt", "locked backup data");
  DeleteFile((destination + L"\\good.txt").c_str());
  DeleteFile((destination + L"\\locked.txt").c_str());
  const SYSTEMTIME calendar = CalendarTime(2020, 1, 1, 0, 0);
  FILETIME baseline;
  Check(SystemTimeToFileTime(&calendar, &baseline), "backup baseline fixture");
  WIN32_FIND_DATA metadata = {};
  Check(CEFile::GetStatus(source.c_str(), &metadata) && (metadata.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY), "directory metadata");
  Check(!CEFile::GetStatus((source + L"\\missing.txt").c_str(), &metadata) && metadata.dwFileAttributes == 0,
        "failed metadata returned success/stale attributes");

  ActionCopy missing;
  AddBackupFolder(missing.GetSourceFolders(), source + L"\\missing-directory");
  AddBackupFolder(missing.GetDestinationFolders(), destination);
  SeedBackupProgress(&missing, baseline);
  Check(!missing.StartAction(nullptr), "missing source directory succeeded");
  CheckUnchangedProgress(&missing, baseline);
  ActionCopy missing_file;
  AddBackupFolder(missing_file.GetSourceFolders(), source + L"\\missing.txt");
  AddBackupFolder(missing_file.GetDestinationFolders(), destination);
  SeedBackupProgress(&missing_file, baseline);
  Check(!missing_file.StartAction(nullptr), "missing selected source file succeeded");
  CheckUnchangedProgress(&missing_file, baseline);

  // A file disappearing after enumeration must fail even when its old timestamp
  // would have made it eligible to skip in an incremental backup.
  ItemRoot source_root;
  source_root.SetName(source.c_str());
  ItemFile vanished(&source_root);
  vanished.SetName(L"missing.txt");
  vanished.SetLastWriteTime(BackupTime(10));
  FilesFolder target_folder(destination.c_str());
  ItemRoot target;
  Check(target.SetUp(&target_folder, FALSE), "direct copy destination fixture");
  missing_file.CalculateFullBackup(&baseline);
  Check(!vanished.ActionCopy(&target, &missing_file), "vanished incremental source silently skipped");
  ControlledArchive vanished_archive;
  SeedBackupProgress(&vanished_archive, baseline);
  vanished_archive.CalculateFullBackup(&baseline);
  CE7Zip entries;
  Check(!vanished.ActionZip(&entries, &vanished_archive) && entries.GetFileCount() == 0, "vanished archive source silently skipped");

  const std::wstring invalid_destination = base + L"\\destination-is-file";
  WriteFixture(invalid_destination, "retain destination fixture");
  Check(!CEFile::CreateFolder(invalid_destination.c_str()), "existing file accepted as directory");
  ActionCopy invalid;
  AddBackupFolder(invalid.GetSourceFolders(), source);
  AddBackupFolder(invalid.GetDestinationFolders(), invalid_destination);
  SeedBackupProgress(&invalid, baseline);
  Check(!invalid.StartAction(nullptr) && ReadFixture(invalid_destination) == "retain destination fixture", "invalid destination succeeded");
  CheckUnchangedProgress(&invalid, baseline);
  ControlledArchive invalid_archive;
  AddBackupFolder(invalid_archive.GetSourceFolders(), source);
  AddBackupFolder(invalid_archive.GetDestinationFolders(), invalid_destination);
  SeedBackupProgress(&invalid_archive, baseline);
  Check(!invalid_archive.StartAction(nullptr) && invalid_archive.writes_ == 0, "failed archive directory creation succeeded");
  CheckUnchangedProgress(&invalid_archive, baseline);

  const HANDLE blocked_directory = CreateFile(
      source.c_str(), GENERIC_WRITE, 0, nullptr, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
  if (blocked_directory == INVALID_HANDLE_VALUE)
    file_ops::Fail(L"fixture_block_enumeration", source, GetLastError());
  Check(blocked_directory != INVALID_HANDLE_VALUE, "blocked enumeration fixture");
  ActionCopy enumeration;
  AddBackupFolder(enumeration.GetSourceFolders(), source);
  AddBackupFolder(enumeration.GetDestinationFolders(), destination);
  SeedBackupProgress(&enumeration, baseline);
  const BOOL enumerated = enumeration.StartAction(nullptr);
  CloseHandle(blocked_directory);
  Check(!enumerated, "unreadable directory enumeration succeeded");
  CheckUnchangedProgress(&enumeration, baseline);

  ActionCopy partial;
  AddBackupFolder(partial.GetSourceFolders(), source);
  AddBackupFolder(partial.GetDestinationFolders(), destination);
  SeedBackupProgress(&partial, baseline);
  const HANDLE locked_file = CreateFile((source + L"\\locked.txt").c_str(), GENERIC_READ, 0, nullptr, OPEN_EXISTING, 0, nullptr);
  Check(locked_file != INVALID_HANDLE_VALUE, "locked copy fixture");
  const BOOL copied_partial = partial.StartAction(nullptr);
  CloseHandle(locked_file);
  Check(!copied_partial && ReadFixture(destination + L"\\good.txt") == "good backup data", "partial backup lost failure/result");
  CheckUnchangedProgress(&partial, baseline);
  Check(partial.StartAction(nullptr) && ReadFixture(destination + L"\\locked.txt") == "locked backup data", "retry successful copy failed");
  Check(BackupTicks(partial.GetTimeOfLastBackup()) > BackupTicks(baseline) && partial.GetBackupsSinceFullSource() == 3,
        "successful copy did not advance progress");

  // An old source still needs copying into a new destination. Equal timestamps
  // also cannot hide a changed file length.
  const std::wstring old_source = base + L"\\old-source";
  Check(CEFile::CreateFolder(old_source.c_str()), "old source fixture");
  WriteFixture(old_source + L"\\old.txt", "new length backup data");
  const HANDLE old_file =
      CreateFile((old_source + L"\\old.txt").c_str(), FILE_WRITE_ATTRIBUTES, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
  Check(old_file != INVALID_HANDLE_VALUE && SetFileTime(old_file, nullptr, nullptr, &baseline), "old source timestamp fixture");
  CloseHandle(old_file);
  ActionCopy old;
  AddBackupFolder(old.GetSourceFolders(), old_source);
  AddBackupFolder(old.GetDestinationFolders(), base + L"\\new-target\\nested");
  const FILETIME recent = BackupTime(BackupTicks(baseline) + 600000000ULL);
  SeedBackupProgress(&old, recent);
  Check(old.StartAction(nullptr) && ReadFixture(base + L"\\new-target\\nested\\old.txt") == "new length backup data",
        "old source omitted from new destination");
  WriteFixture(base + L"\\new-target\\nested\\old.txt", "short");
  const HANDLE short_file = CreateFile(
      (base + L"\\new-target\\nested\\old.txt").c_str(), FILE_WRITE_ATTRIBUTES, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
  Check(short_file != INVALID_HANDLE_VALUE && SetFileTime(short_file, nullptr, nullptr, &baseline), "same-time target fixture");
  CloseHandle(short_file);
  Check(old.StartAction(nullptr) && ReadFixture(base + L"\\new-target\\nested\\old.txt") == "new length backup data",
        "equal timestamp hid different file length");

  ActionCopy multi;
  AddBackupFolder(multi.GetSourceFolders(), source);
  AddBackupFolder(multi.GetSourceFolders(), source + L"\\missing-source");
  AddBackupFolder(multi.GetDestinationFolders(), destination);
  SeedBackupProgress(&multi, baseline);
  Check(!multi.StartAction(nullptr), "multi-source failure was reset by success");
  CheckUnchangedProgress(&multi, baseline);
  ActionCopy multi_target;
  AddBackupFolder(multi_target.GetSourceFolders(), source);
  AddBackupFolder(multi_target.GetDestinationFolders(), invalid_destination);
  AddBackupFolder(multi_target.GetDestinationFolders(), base + L"\\partial-target");
  SeedBackupProgress(&multi_target, baseline);
  Check(!multi_target.StartAction(nullptr) && !CEFile::IsExist((base + L"\\partial-target").c_str()),
        "copy destination preflight mutated another target");
  CheckUnchangedProgress(&multi_target, baseline);
  const std::wstring nested_source = base + L"\\nested-source";
  Check(CEFile::CreateFolder((nested_source + L"\\empty-child").c_str()), "nested empty source fixture");
  Check(CEFile::CreateFolder((nested_source + L"\\child").c_str()), "nested source fixture");
  WriteFixture(nested_source + L"\\child\\file.txt", "nested backup data");
  ActionCopy tree;
  AddBackupFolder(tree.GetSourceFolders(), nested_source, FALSE);
  AddBackupFolder(tree.GetDestinationFolders(), base + L"\\tree-target");
  Check(tree.StartAction(nullptr) && ReadFixture(base + L"\\tree-target\\nested-source\\child\\file.txt") == "nested backup data" &&
            (GetFileAttributes((base + L"\\tree-target\\nested-source\\empty-child").c_str()) & FILE_ATTRIBUTE_DIRECTORY),
        "nested/empty source directories were not copied");
  ActionCopy unconfigured;
  SeedBackupProgress(&unconfigured, baseline);
  Check(!unconfigured.StartAction(nullptr), "unconfigured empty backup succeeded");
  CheckUnchangedProgress(&unconfigured, baseline);
  const std::wstring empty_source = base + L"\\empty-source";
  Check(CEFile::CreateFolder(empty_source.c_str()), "empty source fixture");
  ActionCopy empty;
  AddBackupFolder(empty.GetSourceFolders(), empty_source, FALSE);
  AddBackupFolder(empty.GetDestinationFolders(), base + L"\\empty-target");
  Check(empty.StartAction(nullptr), "configured existing empty source failed");
  const DWORD empty_attributes = GetFileAttributes((base + L"\\empty-target\\empty-source").c_str());
  Check(empty_attributes != INVALID_FILE_ATTRIBUTES && (empty_attributes & FILE_ATTRIBUTE_DIRECTORY),
        "empty source directory not preserved");
  ControlledArchive empty_archive;
  AddBackupFolder(empty_archive.GetSourceFolders(), empty_source);
  AddBackupFolder(empty_archive.GetDestinationFolders(), base + L"\\empty-archive-target");
  Check(empty_archive.StartAction(nullptr) && empty_archive.writes_ == 1 && empty_archive.queued_files_ == 0,
        "configured empty archive source failed");

  ControlledArchive failed_archive;
  AddBackupFolder(failed_archive.GetSourceFolders(), source);
  AddBackupFolder(failed_archive.GetDestinationFolders(), base + L"\\archive-target");
  SeedBackupProgress(&failed_archive, baseline);
  failed_archive.succeed_ = false;
  Check(!failed_archive.StartAction(nullptr) && failed_archive.writes_ == 1 && failed_archive.queued_files_ == 2,
        "archive writer failure ignored");
  CheckUnchangedProgress(&failed_archive, baseline);
  failed_archive.succeed_ = true;
  Check(failed_archive.StartAction(nullptr) && failed_archive.queued_files_ == 2, "controlled archive success failed");
  Check(BackupTicks(failed_archive.GetTimeOfLastBackup()) > BackupTicks(baseline), "successful archive did not advance progress");
  ControlledArchive multi_destination;
  AddBackupFolder(multi_destination.GetSourceFolders(), source);
  AddBackupFolder(multi_destination.GetDestinationFolders(), invalid_destination);
  AddBackupFolder(multi_destination.GetDestinationFolders(), base + L"\\archive-partial");
  SeedBackupProgress(&multi_destination, baseline);
  Check(!multi_destination.StartAction(nullptr) && multi_destination.writes_ == 0,
        "archive preflight mutated a destination after invalid input");
  CheckUnchangedProgress(&multi_destination, baseline);
  std::cout << "missing/locked sources, metadata/enumeration/destination failures, partial results and progress integrity passed\n";
}

void TestFileSync() {
  const std::wstring base =
      FixtureDirectory((L"sync-" + std::to_wstring(GetCurrentProcessId()) + L"-" + std::to_wstring(GetTickCount())).c_str());
  const std::wstring source = base + L"\\source";
  const std::wstring target = base + L"\\target";
  Check(CEFile::CreateFolder((source + L"\\nested\\empty").c_str()), "sync source directories");
  WriteFixture(source + L"\\file.txt", "authoritative source");
  WriteFixture(source + L"\\nested\\\u4f60\u597d.txt", "unicode file");
  ActionSync sync;
  AddBackupFolder(sync.GetSourceFolders(), source);
  AddBackupFolder(sync.GetDestinationFolders(), target);
  Check(sync.StartAction(nullptr) && ReadFixture(target + L"\\file.txt") == "authoritative source" &&
            ReadFixture(target + L"\\nested\\\u4f60\u597d.txt") == "unicode file" &&
            (GetFileAttributes((target + L"\\nested\\empty").c_str()) & FILE_ATTRIBUTE_DIRECTORY),
        "first sync failed");
  WIN32_FILE_ATTRIBUTE_DATA before = {}, after = {};
  GetFileAttributesEx((target + L"\\file.txt").c_str(), GetFileExInfoStandard, &before);
  Check(sync.StartAction(nullptr), "repeat sync failed");
  GetFileAttributesEx((target + L"\\file.txt").c_str(), GetFileExInfoStandard, &after);
  Check(CompareFileTime(&before.ftLastWriteTime, &after.ftLastWriteTime) == 0, "unchanged sync rewrote time");
  WriteFixture(target + L"\\file.txt", "target edit must never propagate");
  WriteFixture(target + L"\\extra.txt", "extra");
  Check(CEFile::CreateFolder((target + L"\\obsolete\\empty").c_str()), "sync extra directory fixture");
  WriteFixture(target + L"\\obsolete\\old.txt", "old");
  Check(sync.StartAction(nullptr) && ReadFixture(source + L"\\file.txt") == "authoritative source" &&
            ReadFixture(target + L"\\file.txt") == "authoritative source" && !CEFile::IsExist((target + L"\\extra.txt").c_str()) &&
            !CEFile::IsExist((target + L"\\obsolete").c_str()),
        "mirror did not restore target/prune extras");
  Check(DeleteFile((source + L"\\nested\\\u4f60\u597d.txt").c_str()), "sync deletion fixture");
  WriteFixture(source + L"\\file.txt", "source update");
  Check(sync.StartAction(nullptr) && ReadFixture(target + L"\\file.txt") == "source update" &&
            !CEFile::IsExist((target + L"\\nested\\\u4f60\u597d.txt").c_str()),
        "source update/deletion did not mirror");
  sync.SetDeleteExtra(FALSE);
  WriteFixture(target + L"\\retain.txt", "retain");
  Check(sync.StartAction(nullptr) && ReadFixture(target + L"\\retain.txt") == "retain", "disabled deletion removed target-only file");
  sync.SetDeleteExtra(TRUE);

  // Read-only and locked source failures must retain the old target and progress
  // and suppress pruning, even when other copies succeeded in the same run.
  WriteFixture(source + L"\\file.txt", "changed source length");
  Check(SetFileAttributes((target + L"\\file.txt").c_str(), FILE_ATTRIBUTE_READONLY), "readonly sync target");
  const FILETIME progress = sync.GetTimeOfLastBackup();
  Check(!sync.StartAction(nullptr) && BackupTicks(sync.GetTimeOfLastBackup()) == BackupTicks(progress) &&
            ReadFixture(target + L"\\retain.txt") == "retain",
        "readonly failure advanced sync/pruned extras");
  sync.SetReplaceReadOnly(TRUE);
  Check(sync.StartAction(nullptr) && ReadFixture(target + L"\\file.txt") == "changed source length", "readonly replacement option failed");
  WriteFixture(target + L"\\readonly-extra.txt", "remove readonly");
  Check(SetFileAttributes((target + L"\\readonly-extra.txt").c_str(), FILE_ATTRIBUTE_READONLY), "readonly extra fixture");
  Check(sync.StartAction(nullptr) && !CEFile::IsExist((target + L"\\readonly-extra.txt").c_str()), "readonly deletion option failed");
  WriteFixture(source + L"\\locked.txt", "locked source");
  WriteFixture(target + L"\\keep-on-failure.txt", "old target retained");
  const HANDLE locked = CreateFile((source + L"\\locked.txt").c_str(), GENERIC_READ, 0, nullptr, OPEN_EXISTING, 0, nullptr);
  Check(locked != INVALID_HANDLE_VALUE, "locked sync source fixture");
  const BOOL copied = sync.StartAction(nullptr);
  CloseHandle(locked);
  Check(!copied && CEFile::IsExist((target + L"\\keep-on-failure.txt").c_str()), "incomplete sync pruned target");
  Check(sync.StartAction(nullptr), "sync retry failed");

  // Replacing a target hard link must unlink that name, never write into its
  // source-side peer through the link.
  WriteFixture(source + L"\\peer.txt", "source peer must stay");
  Check(DeleteFile((target + L"\\file.txt").c_str()) &&
            CreateHardLink((target + L"\\file.txt").c_str(), (source + L"\\peer.txt").c_str(), nullptr),
        "sync hardlink fixture");
  Check(sync.StartAction(nullptr) && ReadFixture(source + L"\\peer.txt") == "source peer must stay" &&
            ReadFixture(target + L"\\file.txt") == "changed source length",
        "target hard link modified source");
  WriteFixture(target + L"\\file.txt", std::string(ReadFixture(source + L"\\file.txt").size(), 'x'));
  WIN32_FIND_DATA source_status = {};
  Check(CEFile::GetStatus((source + L"\\file.txt").c_str(), &source_status), "force sync metadata");
  const HANDLE time_file = CreateFile((target + L"\\file.txt").c_str(), FILE_WRITE_ATTRIBUTES, 0, nullptr, OPEN_EXISTING, 0, nullptr);
  Check(time_file != INVALID_HANDLE_VALUE && SetFileTime(time_file, nullptr, nullptr, &source_status.ftLastWriteTime),
        "same-time target edit");
  CloseHandle(time_file);
  sync.SetOptionOnlyNewAndModified(FALSE);
  const BOOL forced = sync.StartAction(nullptr);
  const DWORD force_error = GetLastError();
  Check(forced != FALSE, ("force sync failed, win32 error " + std::to_string(force_error)).c_str());
  Check(ReadFixture(target + L"\\file.txt") == "changed source length", "force sync skipped equal metadata");
  sync.SetOptionOnlyNewAndModified(TRUE);
  WriteFixture(source + L"\\file.txt", "locked destination replacement");
  const HANDLE target_lock =
      CreateFile((target + L"\\file.txt").c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
  Check(target_lock != INVALID_HANDLE_VALUE, "locked destination fixture");
  const BOOL replaced_locked = sync.StartAction(nullptr);
  CloseHandle(target_lock);
  Check(!replaced_locked && ReadFixture(target + L"\\file.txt") == "changed source length", "failed replacement damaged original target");
  WriteFixture(source + L"\\file.txt", "changed source length");

  auto* settings = static_cast<FilesFolder*>(sync.GetSourceFolders()->GetEntry(0));
  auto* mask = new Filter;
  mask->SetAlias(L"*.tmp");
  settings->GetFilters()->AddEntry(mask);
  WriteFixture(source + L"\\excluded.tmp", "source excluded");
  WriteFixture(target + L"\\excluded.tmp", "target excluded");
  Check(CEFile::CreateFolder((target + L"\\preserve").c_str()), "excluded child parent");
  WriteFixture(target + L"\\preserve\\excluded.tmp", "excluded target only");
  WriteFixture(target + L"\\preserve\\delete.txt", "eligible target only");
  Check(sync.StartAction(nullptr) && ReadFixture(target + L"\\excluded.tmp") == "target excluded" &&
            ReadFixture(target + L"\\preserve\\excluded.tmp") == "excluded target only" &&
            !CEFile::IsExist((target + L"\\preserve\\delete.txt").c_str()),
        "sync filters lost excluded files or failed scoped deletion");
  settings->SetSubFolders(FALSE);
  WriteFixture(source + L"\\nested\\scoped.txt", "outside scope");
  WriteFixture(target + L"\\nested\\target-only.txt", "outside target scope");
  Check(sync.StartAction(nullptr) && !CEFile::IsExist((target + L"\\nested\\scoped.txt").c_str()) &&
            ReadFixture(target + L"\\nested\\target-only.txt") == "outside target scope",
        "nonrecursive sync touched subtrees");
  settings->SetSubFolders(TRUE);

  auto* target_folder = sync.GetDestinationFolders()->GetEntry(0);
  target_folder->SetAlias(source.c_str());
  Check(!sync.StartAction(nullptr), "equal sync roots accepted");
  target_folder->SetAlias((source + L"\\overlap").c_str());
  Check(!sync.StartAction(nullptr) && !CEFile::IsExist((source + L"\\overlap").c_str()), "nested target was created inside source");
  target_folder->SetAlias(base.c_str());
  Check(!sync.StartAction(nullptr) && ReadFixture(source + L"\\file.txt") == "changed source length", "source-inside-target accepted");
  wchar_t short_path[MAX_PATH] = {};
  if (GetShortPathName(source.c_str(), short_path, MAX_PATH)) {
    target_folder->SetAlias(short_path);
    Check(!sync.StartAction(nullptr), "aliased roots accepted");
  }
  target_folder->SetAlias(target.c_str());
  settings->SetAlias((base + L"\\missing").c_str());
  Check(!sync.StartAction(nullptr) && CEFile::IsExist((target + L"\\file.txt").c_str()), "missing source erased target");
  settings->SetAlias((source + L"\\file.txt").c_str());
  Check(!sync.StartAction(nullptr), "sync accepted a source file");
  settings->SetAlias(source.c_str());
  target_folder->SetAlias((source + L"\\file.txt").c_str());
  Check(!sync.StartAction(nullptr), "sync accepted a target file");
  target_folder->SetAlias(target.c_str());
  settings->SetAlias(L"C:relative-source");
  Check(!sync.StartAction(nullptr), "drive-relative sync path accepted");
  settings->SetAlias(source.c_str());

  const std::wstring external = base + L"\\external";
  Check(CEFile::CreateFolder(external.c_str()), "sync external fixture");
  WriteFixture(external + L"\\keep.txt", "external unchanged");
  CreateJunction(source + L"\\link", external);
  Check(!sync.StartAction(nullptr) && ReadFixture(external + L"\\keep.txt") == "external unchanged", "sync followed source junction");
  settings->GetFilters()->GetFlags()->SetFlag(enFILTERS_FOLDERS, TRUE);
  settings->GetFilters()->GetFlags()->SetFlag(enFILTERS_SYMLINK, TRUE);
  Check(sync.StartAction(nullptr), "excluded source junction failed sync");
  Check(RemoveDirectory((source + L"\\link").c_str()), "remove source junction fixture");
  settings->GetFilters()->GetFlags()->SetFlags(0);
  CreateJunction(target + L"\\link", external);
  Check(!sync.StartAction(nullptr) && ReadFixture(external + L"\\keep.txt") == "external unchanged", "sync followed target junction");
  Check(RemoveDirectory((target + L"\\link").c_str()), "remove target junction fixture");
  Check(CEFile::CreateFolder((target + L"\\file.txt-conflict").c_str()), "sync type conflict fixture");
  WriteFixture(source + L"\\file.txt-conflict", "file instead of folder");
  Check(!sync.StartAction(nullptr), "file/directory conflict silently accepted");
  Check(DeleteFile((source + L"\\file.txt-conflict").c_str()), "sync conflict cleanup");

  const std::wstring empty_source = base + L"\\empty-source";
  const std::wstring empty_target = base + L"\\empty-target";
  Check(CEFile::CreateFolder(empty_source.c_str()) && CEFile::CreateFolder(empty_target.c_str()), "empty mirror fixtures");
  WriteFixture(empty_target + L"\\old.txt", "remove when source empty");
  ActionSync empty;
  AddBackupFolder(empty.GetSourceFolders(), empty_source);
  AddBackupFolder(empty.GetDestinationFolders(), empty_target);
  Check(empty.StartAction(nullptr) && !CEFile::IsExist((empty_target + L"\\old.txt").c_str()), "configured empty source did not mirror");
}

void MatchWriteTime(const std::wstring& source, const std::wstring& target) {
  BY_HANDLE_FILE_INFORMATION info = {};
  Check(file_ops::ReadIdentity(source, &info), "verification source time");
  const HANDLE file = CreateFile(target.c_str(), FILE_WRITE_ATTRIBUTES, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
  const BOOL set = file != INVALID_HANDLE_VALUE && SetFileTime(file, nullptr, nullptr, &info.ftLastWriteTime);
  if (file != INVALID_HANDLE_VALUE)
    CloseHandle(file);
  Check(set, "verification same-time fixture");
}

void TestFileFidelityOptions() {
  ActionCopy defaults;
  Check(!defaults.GetVerifyContents() && !defaults.GetAllowDecryptedDestination(), "new copy encryption defaults");
  picojson::object saved;
  Check(defaults.Save(saved), "fidelity defaults save");
  saved.erase("copy_verify_contents");
  saved.erase("copy_allow_decrypted_destination");
  ActionCopy legacy;
  Check(legacy.Load(saved) && !legacy.GetVerifyContents() && legacy.GetAllowDecryptedDestination(), "legacy copy behavior changed");
  saved["copy_verify_contents"] = picojson::value("yes");
  Check(!legacy.Load(saved), "invalid verification setting accepted");

  const std::wstring base =
      FixtureDirectory((L"fidelity-" + std::to_wstring(GetCurrentProcessId()) + L"-" + std::to_wstring(GetTickCount())).c_str());
  const std::wstring source = base + L"\\source", target = base + L"\\target";
  Check(CEFile::CreateFolder(source.c_str()), "fidelity source root");
  WriteFixture(source + L"\\data.bin", std::string(200000, 's'));
  ActionSync sync;
  AddBackupFolder(sync.GetSourceFolders(), source);
  AddBackupFolder(sync.GetDestinationFolders(), target);
  Check(sync.StartAction(nullptr), "fidelity initial copy");
  WriteFixture(target + L"\\data.bin", std::string(200000, 'x'));
  MatchWriteTime(source + L"\\data.bin", target + L"\\data.bin");
  Check(sync.StartAction(nullptr) && ReadFixture(target + L"\\data.bin") == std::string(200000, 'x'),
        "metadata-only incremental behavior changed");
  sync.SetVerifyContents(TRUE);
  Check(sync.StartAction(nullptr) && ReadFixture(target + L"\\data.bin") == std::string(200000, 's'),
        "content verification missed same-size/time target changes");
  int staged = 0;
  ObservedSync unchanged;
  unchanged.ActionSync::operator=(sync);
  unchanged.observe_ = [&](file_ops::Checkpoint point, const std::wstring&) {
    if (point == file_ops::Checkpoint::temporary_name)
      ++staged;
  };
  Check(unchanged.StartAction(nullptr) && staged == 0, "equal verified file was unnecessarily recopied");
  WriteFixture(source + L"\\data.bin:metadata", "source stream");
  WriteFixture(target + L"\\data.bin:metadata", "tampered stream");
  WriteFixture(target + L"\\data.bin:extra", "target only stream");
  MatchWriteTime(source + L"\\data.bin", target + L"\\data.bin");
  Check(sync.StartAction(nullptr) && ReadFixture(target + L"\\data.bin:metadata") == "source stream",
        "verified copy ignored named stream changes");
  const HANDLE extra =
      CreateFile((target + L"\\data.bin:extra").c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
  const DWORD extra_error = GetLastError();
  if (extra != INVALID_HANDLE_VALUE)
    CloseHandle(extra);
  Check(extra == INVALID_HANDLE_VALUE && extra_error == ERROR_FILE_NOT_FOUND, "verified copy retained a target-only stream");
  sync.SetAllowDecryptedDestination(TRUE);
  Check(sync.Save(saved), "fidelity options save");
  ActionSync restored;
  Check(restored.Load(saved) && restored.GetVerifyContents() && restored.GetAllowDecryptedDestination(), "fidelity option round trip");
  // A changed source after enumeration cannot silently replace an old backup.
  FilesFolder source_folder(source.c_str()), target_folder(target.c_str());
  ItemRoot enumerated, destination;
  Check(enumerated.SetUp(&source_folder, TRUE) && destination.SetUp(&target_folder, FALSE) && destination.CreateLocaly(nullptr),
        "fidelity source snapshot");
  WriteFixture(source + L"\\data.bin", "changed after enumeration");
  ActionCopy copy;
  Check(!enumerated.ActionCopy(&destination, &copy) && ReadFixture(target + L"\\data.bin") == std::string(200000, 's'),
        "copy ignored captured source snapshot");
}

void TestFailureDiagnostics() {
  const std::wstring base =
      FixtureDirectory((L"diagnostics-" + std::to_wstring(GetCurrentProcessId()) + L"-" + std::to_wstring(GetTickCount())).c_str());
  WriteFixture(base + L"\\output", "previous bytes");
  ItemRoot guards;
  std::wstring canonical;
  Check(file_ops::ResolveGuarded(base, &guards, &canonical), "diagnostic parent guard");
  const HANDLE lock = CreateFile((base + L"\\output").c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
  Check(lock != INVALID_HANDLE_VALUE, "diagnostic target lock");
  file_ops::StagedFile staged;
  Check(staged.Create(base + L"\\output"), "diagnostic owned output");
  const bool published = staged.Publish(base + L"\\output", &guards, FALSE);
  CloseHandle(lock);
  SetLastError(ERROR_SUCCESS);  // unrelated cleanup/reporting must not erase evidence
  const auto failure = file_ops::GetFailureDiagnostic();
  Check(!published && failure.stage && wcscmp(failure.stage, L"native_rename") == 0 &&
            (failure.error == ERROR_ACCESS_DENIED || failure.error == ERROR_SHARING_VIOLATION) &&
            std::wstring(failure.path) == base + L"\\output" && ReadFixture(base + L"\\output") == "previous bytes",
        "file failure diagnostic lost native stage/error/path");
  file_ops::ResetFailureDiagnostic();
  Check(!file_ops::GetFailureDiagnostic().stage, "file failure diagnostic did not reset");
  const HANDLE reader = CreateFile((base + L"\\output").c_str(),
                                   GENERIC_READ,
                                   FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                                   nullptr,
                                   OPEN_EXISTING,
                                   0,
                                   nullptr);
  Check(reader != INVALID_HANDLE_VALUE, "mapped target fixture");
  const HANDLE mapping = CreateFileMapping(reader, nullptr, PAGE_READONLY, 0, 0, nullptr);
  Check(mapping != nullptr, "mapped target section");
  const void* view = MapViewOfFile(mapping, FILE_MAP_READ, 0, 0, 0);
  Check(view != nullptr, "mapped target view");
  {
    file_ops::StagedFile replacement;
    Check(replacement.Create(base + L"\\output"), "mapped replacement output");
    DWORD written = 0;
    Check(WriteFile(replacement.get(), "new bytes", 9, &written, nullptr) && written == 9 && replacement.Flush(),
          "mapped replacement data");
    const bool mapped_publish = replacement.Publish(base + L"\\output", &guards, FALSE);
    char old_bytes[32] = {};
    DWORD read = 0;
    const bool old_reader_valid = ReadFile(reader, old_bytes, sizeof(old_bytes), &read, nullptr) &&
                                  std::string(old_bytes, read) == "previous bytes" && memcmp(view, "previous bytes", 14) == 0;
    UnmapViewOfFile(view);
    CloseHandle(mapping);
    CloseHandle(reader);
    Check(mapped_publish && old_reader_valid, "delete-shared mapped reader blocked publication or lost its old bytes");
  }
  Check(ReadFixture(base + L"\\output") == "new bytes", "mapped-reader publication lost new output");
  file_ops::ResetFailureDiagnostic();
  std::cout << "native failure stage/error/path survive cleanup and reset passed\n";
}

}  // namespace

void TestThreadedArchiveDiagnostics() {
  const auto base = FixtureDirectory(L"threaded-archive");
  const auto source = base + L"\\source";
  WriteFixture(source, "archive source bytes");
  for (const auto fault : {ArchiveFault::read_failure, ArchiveFault::write_failure}) {
    const auto target = base + (fault == ArchiveFault::read_failure ? L"\\read.7z" : L"\\write.7z");
    WriteFixture(target, "previous archive");
    file_ops::Operation operation(nullptr);
    FaultArchive archive;
    archive.fault_ = fault;
    archive.threaded_ = true;
    Check(archive.AddFileToArchive(L"source", source.c_str()) && !archive.CloseArhive(target.c_str()), "threaded archive failure fixture");
    SetLastError(ERROR_SUCCESS);
    const auto failure = file_ops::GetFailureDiagnostic();
    const auto retained = archive.GetFailureDiagnostic();
    Check(failure.stage && failure.error == static_cast<DWORD>(fault == ArchiveFault::read_failure ? ERROR_READ_FAULT : ERROR_DISK_FULL) &&
              std::wstring(failure.stage) == (fault == ArchiveFault::read_failure ? L"archive_read" : L"archive_write") &&
              std::wstring(failure.path) == (fault == ArchiveFault::read_failure ? source : target) && retained.error == failure.error,
          "compressor-thread stage/error/path lost during close or report transfer");
    Check(ReadFixture(target) == "previous archive" && ReadFixture(source) == "archive source bytes",
          "threaded archive error damaged source or output");
    CheckNoOwnedTemporaries(base);
  }
}

void RunNativeSafetyTests() {
  TestSafeTraversal();
  TestBackupResults();
  TestArchiveIsolation();
  TestAtomicArchivePublication();
  TestFileSync();
  TestNativeCopySafety();
  TestDeleteIdentitySafety();
  TestBoundedAndCancelledOperations();
  TestFileResourceBudgets();
  TestCompactManifest();
  TestFastEnumeration();
  TestSyncFileOwnership();
  TestSyncPruningSafety();
  TestFileFidelityOptions();
  TestRenameApiContracts();
  TestDispositionApiContracts();
  TestSharedReaderPublication();
  TestInterruptedCopyCleanup();
  TestCommittedPublication();
  TestExclusiveNativeCopy();
  TestFailureDiagnostics();
  TestThreadedArchiveDiagnostics();
  const auto usage = file_ops::GetResourceUsage();
  Check(usage.directory_handles == 0 && usage.copy_stream_handles == 0, "headless native suite leaked resources");
  std::cout << "headless native safety passed " << native_checks << " checks across 22 groups\n";
}
