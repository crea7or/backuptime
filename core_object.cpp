// Document modified at : Friday, May 14, 2010 3:21:04 AM , by user : Pavel Sokolov , from computer : CREA7OR
// CECore.cpp: implementation of the CECore class.
#include "stdafx.h"

#include "core_object.h"

#include "event_device.h"
#include "event_system.h"
#include "event_time.h"
#include "item_root.h"
#include "resource.h"

namespace {
const DWORD kMaximumJsonBytes = 64 * 1024 * 1024;

class FileHandle {
 public:

  explicit FileHandle(HANDLE handle) : handle_(handle) {
  }

  ~FileHandle() {
    Close();
  }

  HANDLE get() const {
    return handle_;
  }

  HANDLE Release() {
    const HANDLE handle = handle_;
    handle_ = INVALID_HANDLE_VALUE;
    return handle;
  }

  bool Close() {
    if (handle_ == INVALID_HANDLE_VALUE) {
      return true;
    }
    const HANDLE handle = handle_;
    handle_ = INVALID_HANDLE_VALUE;
    return CloseHandle(handle) != FALSE;
  }

 private:

  HANDLE handle_;
};

bool HasSafeJsonDepth(const std::string& text) {
  unsigned int depth = 0;
  bool quoted = false;
  bool escaped = false;
  for (char character : text) {
    if (quoted) {
      if (escaped) {
        escaped = false;
      } else if (character == '\\') {
        escaped = true;
      } else if (character == '"') {
        quoted = false;
      }
    } else if (character == '"') {
      quoted = true;
    } else if (character == '{' || character == '[') {
      if (++depth > 64) {
        return false;
      }
    } else if (character == '}' || character == ']') {
      if (depth == 0) {
        return false;
      }
      --depth;
    }
  }
  return depth == 0 && !quoted;
}
}  // namespace

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

CoreObject::CoreObject() {
  messages_.reset(new MessagesContainer);
  actions_.reset(new ActionsContainer);
  events_.reset(new EventsContainer);
  schedules_.reset(new SchedulesContainer);
}

CoreObject::~CoreObject() {
  jobs_.CancelAll();
  jobs_.WaitForAll();
  schedules_.reset();
  actions_.reset();
  messages_.reset();
  events_.reset();
}

BOOL CoreObject::SaveSettings() {
  BOOL result = SaveProfileSettings();
  if (client_only_)
    return result;
  result = SerializeContainer(L"messages", GetMessages(), TRUE) && result;
  result = SerializeContainer(L"schedules", GetSchedules(), TRUE) && result;
  if (!result) {
    GetMessages()->AddMessage(L"Some settings could not be saved. Check the user data folder and profile permissions.", MICON_ERROR);
  }
  return result;
}

BOOL CoreObject::SaveProfileSettings() {
  BOOL result = interface_settings_.SaveSettings();
  result = system_settings_.SaveSettings() && result;
  return window_settings_.SaveSettings() && result;
}

BOOL CoreObject::LoadRuntimeSettings() {
  return runtime_settings_.LoadSettings();
}

void CoreObject::StartupError(LPCWSTR message) {
  AfxMessageBox(message);
}

BOOL CoreObject::Start() {
  runtime_settings_.client_only_ = client_only_;
  BOOL result = FALSE;
  // Settings loading
  interface_settings_.LoadSettings();
  system_settings_.LoadSettings();
  window_settings_.LoadSettings();

  if (!LoadRuntimeSettings()) {
    return FALSE;
  }

  CString message;
  std::vector<CString> array;
  languages_container_.GetLanguagesList();
  languages_container_.GetNames(&array);
  if (array.size() > 0) {
    if (GetLanguage()->ActivateLanguage(interface_settings_.language_)) {
      result = TRUE;
    } else {
      if (GetLanguage()->ActivateLanguage(array[0])) {
        result = TRUE;
      } else {
        StartupError(_T("Can not activate language"));
        return FALSE;
      }
    }
  } else {
    StartupError(_T("No Languages found"));
    return FALSE;
  }

  // create actions source container
  ActionPointer action;
  action = new ActionCopy;
  GetActions()->AddEntry(action);
  action = new ActionSync;
  GetActions()->AddEntry(action);
  action = new Action7zip;
  GetActions()->AddEntry(action);
  action = new ActionExecute;
  GetActions()->AddEntry(action);
  action = new ActionShowMessage;
  GetActions()->AddEntry(action);
  action = new ActionPlaySound;
  GetActions()->AddEntry(action);
  action = new ActionPause;
  GetActions()->AddEntry(action);
  action = new ActionDelete;
  GetActions()->AddEntry(action);
  if (client_only_ || GetRunTimeSet()->shutdown_privilege_available_) {
    action = new ActionPower;
    GetActions()->AddEntry(action);
  }

  // create events source container
  EventPointer event;
  event = new EventTime();
  GetEvents()->AddEntry(event);
  event = new EventDevice();
  GetEvents()->AddEntry(event);
  // ystem event is not yet ready
  // lp_ceEvent = new EventSystem();
  // GetEvents()->AddEntry( lp_ceEvent );

  // Items loading
  if (client_only_)
    return result;
  const BOOL messages_loaded = SerializeContainer(L"messages", GetMessages(), FALSE);
  const BOOL schedules_loaded = SerializeContainer(L"schedules", GetSchedules(), FALSE);
  if (!messages_loaded || !schedules_loaded) {
    StartupError(
        L"Saved data could not be loaded. The original files have been preserved. "
        L"Restore messages.json or schedules.json from a backup in the user data folder, then restart BackUpTime.");
    return FALSE;
  }

  return result;
}

bool CoreObject::WriteJsonFile(const CString& path, const std::string& contents) {
  file_ops::ResetFailureDiagnostic();
  std::wstring target, parent, canonical;
  ItemRoot guards;
  if (contents.size() > kMaximumJsonBytes || !file_ops::OrdinaryPath(path, &target) || !file_ops::Parent(target, &parent) ||
      !file_ops::ResolveGuarded(parent, &guards, &canonical) || !file_ops::EnsureDirectory(parent, &guards)) {
    return false;
  }
  const file_ops::Observer observe = [this](file_ops::Checkpoint point, const std::wstring& name) {
    OnPersistenceCheckpoint(point, name);
  };
  file_ops::StagedFile staged;
  if (!staged.Create(target, observe)) {
    return false;
  }
  HANDLE duplicate = INVALID_HANDLE_VALUE;
  if (!DuplicateHandle(GetCurrentProcess(), staged.get(), GetCurrentProcess(), &duplicate, 0, FALSE, DUPLICATE_SAME_ACCESS)) {
    return false;
  }
  FileHandle output(duplicate);
  size_t offset = 0;
  while (offset < contents.size()) {
    DWORD written = 0;
    const DWORD remaining = static_cast<DWORD>(contents.size() - offset);
    if (!WritePersistence(output.get(), contents.data() + offset, remaining, &written) || !written || written > remaining) {
      return file_ops::Fail(L"persistence_write", target);
    }
    offset += written;
  }
  const BOOL flushed = FlushPersistence(output.get());
  const DWORD flush_error = GetLastError();
  const BOOL closed = ClosePersistence(output.Release());
  if (!flushed || !closed) {
    return file_ops::Fail(flushed ? L"persistence_close" : L"persistence_flush", target, flushed ? GetLastError() : flush_error);
  }
  OnPersistenceCheckpoint(file_ops::Checkpoint::temporary_copied, staged.path());
  return staged.Publish(target, &guards, FALSE, observe);
}

BOOL CoreObject::WritePersistence(HANDLE file, const void* data, DWORD size, DWORD* written) {
  return WriteFile(file, data, size, written, nullptr);
}

BOOL CoreObject::FlushPersistence(HANDLE file) {
  return FlushFileBuffers(file);
}

BOOL CoreObject::ClosePersistence(HANDLE file) {
  return CloseHandle(file);
}

BOOL CoreObject::SerializeContainer(LPCWSTR filename, AbstractContainerPointer container, BOOL store) {
  std::unique_lock<std::recursive_mutex> message_lock(*GetMessages()->GetCriticalSection(), std::defer_lock);
  if (container == GetMessages()) {
    message_lock.lock();
  }
  std::lock_guard<std::mutex> persistence_lock(persistence_mutex_);
  CString path = GetRunTimeSet()->user_data_folder_;
  CEHelper::CompleteSlash(&path);
  path += filename;
  path += L".json";
  // Windows paths are case-insensitive. Keep the on-disk spelling unchanged.
  CString key(path);
  key.MakeLower();
  const std::wstring failure_key(key.GetString());
  if (store && failed_load_paths_.count(failure_key) != 0) {
    return FALSE;
  }
  if (!store) {
    // Leave this guard set for every unsuccessful exit, including exceptions.
    failed_load_paths_.insert(failure_key);
  }
  try {
    if (store) {
      picojson::object object;
      // "schedules" is the historical root key for both persisted containers.
      return container->Save(object, "schedules") && WriteJsonFile(path, picojson::value(object).serialize());
    }
    FileHandle file(CreateFile(path, GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr));
    if (file.get() == INVALID_HANDLE_VALUE) {
      if (GetLastError() == ERROR_FILE_NOT_FOUND) {
        failed_load_paths_.erase(failure_key);
        return TRUE;
      }
      return FALSE;
    }
    LARGE_INTEGER size = {};
    if (!GetFileSizeEx(file.get(), &size) || size.QuadPart <= 0 || size.QuadPart > kMaximumJsonBytes) {
      return FALSE;
    }
    std::string contents(static_cast<size_t>(size.QuadPart), '\0');
    DWORD read = 0;
    if (!ReadFile(file.get(), &contents[0], static_cast<DWORD>(contents.size()), &read, nullptr) || read != contents.size() ||
        !HasSafeJsonDepth(contents)) {
      return FALSE;
    }
    picojson::value json;
    std::string error;
    const auto end = picojson::parse(json, contents.begin(), contents.end(), &error);
    if (!error.empty() || !json.is<picojson::object>()) {
      return FALSE;
    }
    for (auto trailing = end; trailing != contents.end(); ++trailing) {
      if (*trailing != ' ' && *trailing != '\t' && *trailing != '\r' && *trailing != '\n') {
        return FALSE;
      }
    }
    if (!container->Load(json.get<picojson::object>(), "schedules")) {
      return FALSE;
    }
    failed_load_paths_.erase(failure_key);
    return TRUE;
  } catch (CException* error) {
    error->Delete();
  } catch (const std::exception&) {}
  return FALSE;
}
