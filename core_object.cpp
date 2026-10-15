// Document modified at : Friday, May 14, 2010 3:21:04 AM , by user : Pavel Sokolov , from computer : CREA7OR
// CECore.cpp: implementation of the CECore class.
#include "stdafx.h"

#include "core_object.h"

#include "event_device.h"
#include "event_system.h"
#include "event_time.h"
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

bool WriteJsonFile(const CString& path, const std::string& contents) {
  if (contents.size() > kMaximumJsonBytes) {
    return false;
  }
  const int slash = path.ReverseFind(L'\\');
  if (slash < 0) {
    return false;
  }
  wchar_t temporary[MAX_PATH];
  if (!GetTempFileName(path.Left(slash + 1), L"bkt", 0, temporary)) {
    return false;
  }
  FileHandle file(CreateFile(temporary, GENERIC_WRITE, 0, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr));
  DWORD written = 0;
  bool success = file.get() != INVALID_HANDLE_VALUE &&
                 WriteFile(file.get(), contents.data(), static_cast<DWORD>(contents.size()), &written, nullptr) &&
                 written == contents.size() && FlushFileBuffers(file.get());
  success = file.Close() && success;
  if (success) {
    // Same-directory rename: never truncate the destination or fall back to copy.
    success = MoveFileEx(temporary, path, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != FALSE;
  }
  if (!success) {
    DeleteFile(temporary);
  }
  return success;
}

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
  jobsContainer.WaitForAll();
  schedules_.reset();
  actions_.reset();
  messages_.reset();
  events_.reset();
}

BOOL CoreObject::SaveSettings() {
  BOOL result = m_ceSettingsInterface.SaveSettings();
  result = m_ceSettingsSystem.SaveSettings() && result;
  result = m_ceSettingsWindows.SaveSettings() && result;
  result = SerializeContainer(L"messages", GetMessages(), TRUE) && result;
  result = SerializeContainer(L"schedules", GetSchedules(), TRUE) && result;
  if (!result) {
    GetMessages()->AddMessage(L"Some settings could not be saved. Check the user data folder and profile permissions.", MICON_ERROR);
  }
  return result;
}

BOOL CoreObject::Start() {
  BOOL result = FALSE;
  // Settings loading
  m_ceSettingsInterface.LoadSettings();
  m_ceSettingsSystem.LoadSettings();
  m_ceSettingsWindows.LoadSettings();

  if (!m_ceSettingsRunTime.LoadSettings()) {
    return FALSE;
  }

  CString l_csMessage;
  std::vector<CString> l_csaArray;
  m_ceLanguagesContainer.GetLanguagesList();
  m_ceLanguagesContainer.GetNames(&l_csaArray);
  if (l_csaArray.size() > 0) {
    if (GetLanguage()->ActivateLanguage(m_ceSettingsInterface.m_csLanguage)) {
      result = TRUE;
    } else {
      if (GetLanguage()->ActivateLanguage(l_csaArray[0])) {
        result = TRUE;
      } else {
        AfxMessageBox(_T("Can not activate language"));
        return FALSE;
      }
    }
  } else {
    AfxMessageBox(_T("No Languages found"));
    return FALSE;
  }

  // create actions source container
  LPACTION lp_ceAction;
  lp_ceAction = new ActionCopy;
  GetActions()->AddEntry(lp_ceAction);
  lp_ceAction = new ActionSync;
  GetActions()->AddEntry(lp_ceAction);
  lp_ceAction = new Action7zip;
  GetActions()->AddEntry(lp_ceAction);
  lp_ceAction = new ActionExecute;
  GetActions()->AddEntry(lp_ceAction);
  lp_ceAction = new ActionShowMessage;
  GetActions()->AddEntry(lp_ceAction);
  lp_ceAction = new ActionPlaySound;
  GetActions()->AddEntry(lp_ceAction);
  lp_ceAction = new ActionPause;
  GetActions()->AddEntry(lp_ceAction);
  lp_ceAction = new ActionDelete;
  GetActions()->AddEntry(lp_ceAction);
  if (Core()->GetRunTimeSet()->m_boolPrivelegiesForShutdown) {
    lp_ceAction = new ActionPower;
    GetActions()->AddEntry(lp_ceAction);
  }

  // create events source container
  LPEVENT lp_ceEvent;
  lp_ceEvent = new EventTime();
  GetEvents()->AddEntry(lp_ceEvent);
  lp_ceEvent = new EventDevice();
  GetEvents()->AddEntry(lp_ceEvent);
  // ystem event is not yet ready
  // lp_ceEvent = new EventSystem();
  // GetEvents()->AddEntry( lp_ceEvent );

  // Items loading
  const BOOL messages_loaded = SerializeContainer(L"messages", GetMessages(), FALSE);
  const BOOL schedules_loaded = SerializeContainer(L"schedules", GetSchedules(), FALSE);
  if (!messages_loaded || !schedules_loaded) {
    AfxMessageBox(
        L"Saved data could not be loaded. The original files have been preserved. "
        L"Restore messages.json or schedules.json from a backup in the user data folder, then restart BackUpTime.");
    return FALSE;
  }

  return result;
}

BOOL CoreObject::SerializeContainer(LPCWSTR filename, LPABSTRACTCONTAINER container, BOOL store) {
  std::unique_lock<std::recursive_mutex> message_lock(*GetMessages()->GetCriticalSection(), std::defer_lock);
  if (container == GetMessages()) {
    message_lock.lock();
  }
  std::lock_guard<std::mutex> persistence_lock(persistence_mutex_);
  CString path = GetRunTimeSet()->m_csUserDataFolder;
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
