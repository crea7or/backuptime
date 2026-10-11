// Document modified at : Sunday, January 24, 2010 4:12:19 AM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"

#include "folder_custom.h"

#include "folder_custom_dialog.h"
#include "folder_dialog.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

FolderCustom::FolderCustom() {
  type = TYPE_FOLDER_CUSTOM;
  customType = CUSTOM_FOLDER_TYPE::ENVIRONMENT;
  m_byteHkey = 0;
}

FolderCustom::~FolderCustom() {
}

LPENTRY FolderCustom::GetNewCopy() {
  LPFOLDERCUSTOM entryPtr = new FolderCustom;
  *entryPtr = *this;
  return entryPtr;
}

int FolderCustom::GetImage() {
  return ICON_FOLDER_CUSTOM;
}

void FolderCustom::SetEventData(const EVENT_RESULT& value) {
  eventResult = value;
}

CUSTOM_FOLDER_TYPE FolderCustom::GetCustomType() const {
  return customType;
}

void FolderCustom::SetCustomType(const CUSTOM_FOLDER_TYPE folder_type) {
  customType = folder_type;
}

BYTE FolderCustom::GetHkey() const {
  return m_byteHkey;
}

void FolderCustom::SetHkey(BYTE l_byteHkey) {
  m_byteHkey = l_byteHkey;
}

bool FolderCustom::Save(picojson::object& entryObject) {
  if (!FolderDynamic::Save(entryObject)) {
    return false;
  }

  entryObject["custom_type"] = picojson::value((int64_t)customType);
  if (customType == CUSTOM_FOLDER_TYPE::REGISTRY) {
    entryObject["hkey"] = picojson::value((int64_t)m_byteHkey);
  }

  return true;
}

bool FolderCustom::Load(picojson::object& entryObject) {
  if (!FolderDynamic::Load(entryObject)) {
    return false;
  }

  customType = (CUSTOM_FOLDER_TYPE)picojson::getInt64(entryObject, "custom_type", 0);
  if (customType == CUSTOM_FOLDER_TYPE::REGISTRY) {
    m_byteHkey = (BYTE)picojson::getInt64(entryObject, "hkey", 0);
  }

  return true;
}

BOOL FolderCustom::Edit(DWORD l_dwordValue) {
  BOOL result = FALSE;
  CEDialog* dialogPtr = NULL;
  if (l_dwordValue == 0) {
    dialogPtr = new FolderDialog(this);
  } else if (l_dwordValue == 1) {
    dialogPtr = new FolderCustomDialog(this);
  }
  if (dialogPtr != NULL) {
    if (dialogPtr->DoModal() == IDOK) {
      result = TRUE;
    }
    delete dialogPtr;
    Calculate();
  }
  return result;
}

LPCWSTR FolderCustom::GetAlias() {
  alias = MakePreview(customType, description, m_csConfiguration, m_byteHkey, &eventResult);
  return Entry::GetAlias();
}

CString FolderCustom::MakePreview(
    CUSTOM_FOLDER_TYPE custom_type, LPCWSTR descriptionPtr, LPCWSTR configurationPtr, BYTE hkeyValue, EVENT_RESULT* eventResultPtr) {
  CString result;
  if (!configurationPtr) {
    return result;
  }

  if (custom_type == CUSTOM_FOLDER_TYPE::REGISTRY) {
    HKEY hkeyRoot;
    HKEY hkeyValueKey;
    switch (hkeyValue) {
      case 1:
        hkeyRoot = HKEY_LOCAL_MACHINE;
        break;
      case 2:
        hkeyRoot = HKEY_CLASSES_ROOT;
        break;
      default:
        hkeyRoot = HKEY_CURRENT_USER;
        break;
    };
    if (RegOpenKeyEx(hkeyRoot, configurationPtr, 0, KEY_QUERY_VALUE, &hkeyValueKey) == ERROR_SUCCESS) {
      DWORD value_type = 0;
      DWORD bytes = 0;
      if (RegQueryValueEx(hkeyValueKey, descriptionPtr, nullptr, &value_type, nullptr, &bytes) == ERROR_SUCCESS &&
          (value_type == REG_SZ || value_type == REG_EXPAND_SZ) && bytes % sizeof(wchar_t) == 0 && bytes <= 32768 * sizeof(wchar_t)) {
        std::vector<wchar_t> value(bytes / sizeof(wchar_t) + 1, L'\0');
        const DWORD capacity = bytes;
        if (RegQueryValueEx(hkeyValueKey, descriptionPtr, nullptr, &value_type, reinterpret_cast<BYTE*>(value.data()), &bytes) ==
                ERROR_SUCCESS &&
            bytes <= capacity && bytes % sizeof(wchar_t) == 0 && (value_type == REG_SZ || value_type == REG_EXPAND_SZ)) {
          result = value.data();
          if (value_type == REG_EXPAND_SZ) {
            result = MakePreview(CUSTOM_FOLDER_TYPE::ENVIRONMENT, nullptr, result, 0, nullptr);
          }
        }
      }
      RegCloseKey(hkeyValueKey);
    }
  } else if (custom_type == CUSTOM_FOLDER_TYPE::ENVIRONMENT) {
    // nSize and the return value are character counts, including the terminator.
    DWORD required = ExpandEnvironmentStrings(configurationPtr, nullptr, 0);
    for (int attempt = 0; attempt < 3 && required != 0 && required <= 32768; ++attempt) {
      std::vector<wchar_t> value(required, L'\0');
      const DWORD written = ExpandEnvironmentStrings(configurationPtr, value.data(), required);
      if (written != 0 && written <= required) {
        result = value.data();
        break;
      }
      required = written;
    }
  } else if (custom_type == CUSTOM_FOLDER_TYPE::EVENT_RESULT) {
    if (eventResultPtr == NULL) {
      result = L"EVENT_RESULT_DISK:\\";
    } else {
      if (eventResultPtr->type != TYPE_EVENT_DEVICE || eventResultPtr->eventData.size() != 3 || eventResultPtr->eventData[1] != L':' ||
          eventResultPtr->eventData[2] != L'\\' ||
          !((eventResultPtr->eventData[0] >= L'A' && eventResultPtr->eventData[0] <= L'Z') ||
            (eventResultPtr->eventData[0] >= L'a' && eventResultPtr->eventData[0] <= L'z'))) {
        return CString();
      }
      // A device suffix cannot redirect the job to another root or escape it.
      const std::wstring suffix(configurationPtr);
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
      result = eventResultPtr->eventData.c_str();
      CEHelper::CompleteSlash(&result);
    }

    result += configurationPtr;
  }

  return result;
}
