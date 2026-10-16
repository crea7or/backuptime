// Document modified at : Sunday, January 24, 2010 4:12:19 AM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"

#include "folder_custom.h"


#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

FolderCustom::FolderCustom() {
  type_ = TYPE_FOLDER_CUSTOM;
  custom_type_ = CustomFolderType::ENVIRONMENT;
  hkey_ = 0;
}

FolderCustom::~FolderCustom() {
}

EntryPointer FolderCustom::GetNewCopy() {
  FolderCustomPointer entry = new FolderCustom;
  *entry = *this;
  return entry;
}

void FolderCustom::SetEventData(const EventResult& value) {
  event_result_ = value;
}

CustomFolderType FolderCustom::GetCustomType() const {
  return custom_type_;
}

void FolderCustom::SetCustomType(const CustomFolderType folder_type) {
  custom_type_ = folder_type;
}

BYTE FolderCustom::GetHkey() const {
  return hkey_;
}

void FolderCustom::SetHkey(BYTE hkey) {
  hkey_ = hkey;
}

bool FolderCustom::Save(picojson::object& entry_object) {
  if (!FolderDynamic::Save(entry_object)) {
    return false;
  }

  entry_object["custom_type"] = picojson::value((int64_t)custom_type_);
  if (custom_type_ == CustomFolderType::REGISTRY) {
    entry_object["hkey"] = picojson::value((int64_t)hkey_);
  }

  return true;
}

bool FolderCustom::Load(picojson::object& entry_object) {
  if (!FolderDynamic::Load(entry_object)) {
    return false;
  }

  custom_type_ = (CustomFolderType)picojson::getInt64(entry_object, "custom_type", 0);
  if (custom_type_ == CustomFolderType::REGISTRY) {
    hkey_ = (BYTE)picojson::getInt64(entry_object, "hkey", 0);
  }

  return true;
}

LPCWSTR FolderCustom::GetAlias() {
  alias_ = MakePreview(custom_type_, description_, configuration_, hkey_, &event_result_);
  return Entry::GetAlias();
}

CString FolderCustom::MakePreview(
    CustomFolderType custom_type, LPCWSTR description, LPCWSTR configuration, BYTE hkey_value, EventResult* event_result) {
  CString result;
  if (!configuration) {
    return result;
  }

  if (custom_type == CustomFolderType::REGISTRY) {
    HKEY hkey_root;
    HKEY hkey_value_key;
    switch (hkey_value) {
      case 1:
        hkey_root = HKEY_LOCAL_MACHINE;
        break;
      case 2:
        hkey_root = HKEY_CLASSES_ROOT;
        break;
      default:
        hkey_root = HKEY_CURRENT_USER;
        break;
    };
    if (RegOpenKeyEx(hkey_root, configuration, 0, KEY_QUERY_VALUE, &hkey_value_key) == ERROR_SUCCESS) {
      DWORD value_type = 0;
      DWORD bytes = 0;
      if (RegQueryValueEx(hkey_value_key, description, nullptr, &value_type, nullptr, &bytes) == ERROR_SUCCESS &&
          (value_type == REG_SZ || value_type == REG_EXPAND_SZ) && bytes % sizeof(wchar_t) == 0 && bytes <= 32768 * sizeof(wchar_t)) {
        std::vector<wchar_t> value(bytes / sizeof(wchar_t) + 1, L'\0');
        const DWORD capacity = bytes;
        if (RegQueryValueEx(hkey_value_key, description, nullptr, &value_type, reinterpret_cast<BYTE*>(value.data()), &bytes) ==
                ERROR_SUCCESS &&
            bytes <= capacity && bytes % sizeof(wchar_t) == 0 && (value_type == REG_SZ || value_type == REG_EXPAND_SZ)) {
          result = value.data();
          if (value_type == REG_EXPAND_SZ) {
            result = MakePreview(CustomFolderType::ENVIRONMENT, nullptr, result, 0, nullptr);
          }
        }
      }
      RegCloseKey(hkey_value_key);
    }
  } else if (custom_type == CustomFolderType::ENVIRONMENT) {
    // nSize and the return value are character counts, including the terminator.
    DWORD required = ExpandEnvironmentStrings(configuration, nullptr, 0);
    for (int attempt = 0; attempt < 3 && required != 0 && required <= 32768; ++attempt) {
      std::vector<wchar_t> value(required, L'\0');
      const DWORD written = ExpandEnvironmentStrings(configuration, value.data(), required);
      if (written != 0 && written <= required) {
        result = value.data();
        break;
      }
      required = written;
    }
  } else if (custom_type == CustomFolderType::EVENT_RESULT) {
    if (event_result == NULL) {
      result = L"EVENT_RESULT_DISK:\\";
    } else {
      if (event_result->type != TYPE_EVENT_DEVICE || event_result->event_data.size() != 3 || event_result->event_data[1] != L':' ||
          event_result->event_data[2] != L'\\' ||
          !((event_result->event_data[0] >= L'A' && event_result->event_data[0] <= L'Z') ||
            (event_result->event_data[0] >= L'a' && event_result->event_data[0] <= L'z'))) {
        return CString();
      }
      // A device suffix cannot redirect the job to another root or escape it.
      const std::wstring suffix(configuration);
      if (suffix.find(L':') != std::wstring::npos || (!suffix.empty() && (suffix[0] == L'\\' || suffix[0] == L'/'))) {
        return CString();
      }
      size_t begin = 0;
      while (begin <= suffix.size()) {
        const size_t end = suffix.find_first_of(L"\\/", begin);
        if (suffix.substr(begin, end == std::wstring::npos ? end : end - begin) == L"..") {
          return CString();
        }
        if (end == std::wstring::npos) {
          break;
        }
        begin = end + 1;
      }
      result = event_result->event_data.c_str();
      CEHelper::CompleteSlash(&result);
    }

    result += configuration;
  }

  return result;
}
