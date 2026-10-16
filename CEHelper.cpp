// Document modified at : Wednesday, June 09, 2010 4:26:35 AM , by user : Pavel Sokolov , from computer : CREA7OR
// CEHelper.cpp: implementation of the CEHelper class.
#include "stdafx.h"

#include "CEHelper.h"

#include <memory>
#include <vector>

#include "size_utils.h"
// #include <Shlobj.h>

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

CEHelper::CEHelper() {
}

CEHelper::~CEHelper() {
}

#ifdef _UNICODE
CString CEHelper::ASCIItoUNICODE(LPCSTR text) {
  CString wide;
  if (text == nullptr || *text == '\0') {
    return wide;
  }
  const int length = size_utils::CheckedSize<int>(strlen(text));
  const int size = MultiByteToWideChar(CP_ACP, 0, text, length, nullptr, 0);
  if (size > 0) {
    const int converted = MultiByteToWideChar(CP_ACP, 0, text, length, wide.GetBufferSetLength(size), size);
    wide.ReleaseBuffer(converted);
  }
  return wide;
}

LPSTR CEHelper::UNICODEtoASCII(CString* unicode_text, UINT code_page) {
  LPSTR new_ascii = NULL;

  int size = WideCharToMultiByte(code_page, NULL, LPCWSTR(*unicode_text), unicode_text->GetLength(), NULL, NULL, NULL, NULL);

  if (size > 0) {
    new_ascii = LPSTR(malloc(size + 1));
    memset(new_ascii, 0, size + 1);
    size = WideCharToMultiByte(code_page, NULL, LPCWSTR(*unicode_text), unicode_text->GetLength(), new_ascii, size, NULL, NULL);
  }

  return new_ascii;
}

#endif

void CEHelper::GetTDFormat(CTime* time, CString* result, BOOL no_sec) {
  SYSTEMTIME sys_time;
  time->GetAsSystemTime(sys_time);
  CEHelper::GetTimeAndDateFormat(&sys_time, NULL, NULL, result, no_sec);
}

void CEHelper::GetTimeAndDateFormat(SYSTEMTIME* system_time, LPCWSTR format_time, LPCWSTR format_date, CString* result, BOOL no_sec) {
  LCTYPE time_date = LOCALE_SSHORTDATE;
  result->Empty();
  GetTimeDateFormat(system_time, format_time, format_date, result, time_date, no_sec);
}

void CEHelper::GetTimeDateFormat(
    SYSTEMTIME* system_time, LPCWSTR time_format, LPCWSTR date_format, CString* result, LCTYPE date_type, BOOL no_seconds) {
  std::vector<wchar_t> date_pattern;
  std::vector<wchar_t> time_pattern;
  if (date_format == nullptr) {
    const int size = GetLocaleInfo(LOCALE_USER_DEFAULT, date_type, nullptr, 0);
    if (size > 0) {
      date_pattern.resize(size);
      if (GetLocaleInfo(LOCALE_USER_DEFAULT, date_type, date_pattern.data(), size) > 0) {
        date_format = date_pattern.data();
      }
    }
  }
  if (date_format != nullptr) {
    const int size = GetDateFormat(LOCALE_USER_DEFAULT, 0, system_time, date_format, nullptr, 0);
    if (size > 0) {
      std::vector<wchar_t> text(size);
      if (GetDateFormat(LOCALE_USER_DEFAULT, 0, system_time, date_format, text.data(), size) > 0) {
        *result += text.data();
      }
    }
  }
  if (time_format == nullptr) {
    const int size = GetLocaleInfo(LOCALE_USER_DEFAULT, LOCALE_STIMEFORMAT, nullptr, 0);
    if (size > 0) {
      time_pattern.resize(size);
      if (GetLocaleInfo(LOCALE_USER_DEFAULT, LOCALE_STIMEFORMAT, time_pattern.data(), size) > 0) {
        time_format = time_pattern.data();
      }
    }
  }
  if (time_format != nullptr) {
    const DWORD flags = no_seconds ? TIME_NOSECONDS : 0;
    const int size = GetTimeFormat(LOCALE_USER_DEFAULT, flags, system_time, time_format, nullptr, 0);
    if (size > 0) {
      std::vector<wchar_t> text(size);
      if (GetTimeFormat(LOCALE_USER_DEFAULT, flags, system_time, time_format, text.data(), size) > 0) {
        if (!result->IsEmpty()) {
          *result += L' ';
        }
        *result += text.data();
      }
    }
  }
}

DWORD CEHelper::RecommendMemoryBufferSize() {
  MEMORYSTATUSEX memory = {};
  memory.dwLength = sizeof(memory);
  if (!GlobalMemoryStatusEx(&memory)) {
    return 16384;
  }
  const DWORD64 recommendation = memory.ullAvailPhys / 10;
  if (recommendation < 16384) {
    return 16384;
  }
  if (recommendation > MAXDWORD) {
    return MAXDWORD;
  }
  return static_cast<DWORD>(recommendation);
}

LPBYTE CEHelper::AllocateBuffer(DWORD64 item_size, LPDWORD buffer_size) {
  LPBYTE buffer = NULL;
  *buffer_size = RecommendMemoryBufferSize();
  if (item_size < *buffer_size) {
    *buffer_size = DWORD(item_size);
  }
  buffer = LPBYTE(VirtualAlloc(NULL, *buffer_size, MEM_COMMIT, PAGE_READWRITE));
  return buffer;
}

void CEHelper::FreeBuffer(LPBYTE buffer) {
  VirtualFree(buffer, 0, MEM_RELEASE);
}

int CEHelper::CountTheSymbols(LPCWSTR string, TCHAR symbol) {
  int result = 0;
  int size = size_utils::CheckedSize<int>(_tcslen(string));
  if (size > 0) {
    for (int cnt = 0; cnt < size; cnt++) {
      if (string[cnt] == symbol) {
        result++;
      }
    }
  }
  return result;
}

void CEHelper::PlayBeep() {
  Beep(1000, 500);
}

BOOL CEHelper::WriteStringToRegistry(HKEY root_key, LPCWSTR subkey, LPCWSTR value_name, LPCWSTR value) {
  const DWORD bytes = size_utils::CheckedSize<DWORD>((_tcslen(value) + 1) * sizeof(TCHAR));
  HKEY key = nullptr;
  if (RegOpenKeyEx(root_key, subkey, 0, KEY_WRITE | KEY_SET_VALUE, &key) == ERROR_SUCCESS) {
    const LONG result = RegSetValueEx(key, value_name, 0, REG_SZ, reinterpret_cast<const BYTE*>(value), bytes);
    RegCloseKey(key);
    return result == ERROR_SUCCESS;
  }
  return FALSE;
}

BOOL CEHelper::DeleteStringFromRegistry(HKEY root, LPCWSTR subkey, LPCWSTR value_name) {
  HKEY key = nullptr;
  LONG result = RegOpenKeyEx(root, subkey, 0, KEY_QUERY_VALUE, &key);
  if (result == ERROR_FILE_NOT_FOUND) {
    return TRUE;
  }
  if (result != ERROR_SUCCESS) {
    return FALSE;
  }
  result = RegQueryValueEx(key, value_name, nullptr, nullptr, nullptr, nullptr);
  RegCloseKey(key);
  if (result == ERROR_FILE_NOT_FOUND) {
    return TRUE;
  }
  if (result != ERROR_SUCCESS || RegOpenKeyEx(root, subkey, 0, KEY_SET_VALUE, &key) != ERROR_SUCCESS) {
    return FALSE;
  }
  result = RegDeleteValue(key, value_name);
  RegCloseKey(key);
  return result == ERROR_SUCCESS || result == ERROR_FILE_NOT_FOUND;
}

void CEHelper::ArrayToCombo(CComboBox* combo_box, std::vector<CString>* paths, std::vector<void*>* array, LPCWSTR select) {
  int added = 0;
  CString input_text, output_text;
  for (int cnt = 0; cnt < paths->size(); cnt++) {
    added = combo_box->AddString((*paths)[cnt]);
    if (array != NULL) {
      combo_box->SetItemDataPtr(added, (*array)[cnt]);
    }
  }
  if (select != NULL) {
    combo_box->SelectString(-1, select);
  } else {
    combo_box->SetCurSel(0);
  }
}

void CEHelper::CompleteSlash(CString* text_output) {
  if (text_output->GetLength() > 1) {
    if (text_output->GetAt(text_output->GetLength() - 1) != TCHAR(92)) {
      *text_output += TCHAR(92);
    }
  }
}

void CEHelper::RemoveSlash(CString* text_output) {
  if (text_output->GetLength() > 1) {
    if (text_output->GetAt(text_output->GetLength() - 1) == TCHAR(92)) {
      text_output->Delete((text_output->GetLength() - 1));
    }
  }
}

void CEHelper::RemoveForwardSlash(CString* text_output) {
  if (text_output->GetLength() > 1) {
    if (text_output->GetAt(0) == TCHAR(92)) {
      text_output->Delete(0);
    }
  }
}

void CEHelper::MakeBytesSizeString(CString* text_output, DWORD64 byte_count) {
  text_output->Empty();
  long double numeric_value = static_cast<long double>(static_cast<__int64>(byte_count));
  float scaled_value;
  CString formatted_value, type = _T( " b" );
  if (numeric_value > 999999999999) {
    numeric_value /= 1099511627776;
    type = _T( " Tb" );
  }
  if (numeric_value > 999999999) {
    numeric_value /= 1073741824;
    type = _T( " Gb" );
  }
  if (numeric_value > 999999) {
    numeric_value /= 1048576;
    type = _T( " Mb" );
  }
  if (numeric_value > 999) {
    numeric_value /= 1024;
    type = _T( " Kb" );
  }
  scaled_value = float(numeric_value);
  formatted_value.Format(_T( "%f" ), scaled_value);
  if (formatted_value.GetLength() > 5) {
    formatted_value = formatted_value.Left(5);
  }
  formatted_value += type;
  *text_output = formatted_value;
}

void CEHelper::MakeTimeSizeString(CString* text_output, DWORD time) {
  text_output->Empty();
  DWORD sec = time / 1000;
  DWORD val;
  CString formatted_value, temporary_text;
  if (sec > 3600) {
    val = sec / 3600;
    sec = sec - (val * 3600);
    formatted_value.Format(_T( "%d:" ), val);
    *text_output += formatted_value;
  }

  if ((sec > 60) || (formatted_value.IsEmpty() == FALSE)) {
    val = sec / 60;
    sec = sec - (val * 60);
    formatted_value.Format(_T( "%d:" ), val);
    *text_output += formatted_value;
  }

  formatted_value.Format(_T( "%d" ), sec);
  *text_output += formatted_value;
  float scaled_value = float(time - ((time / 1000) * 1000));
  formatted_value.Format(_T( ".%f" ), scaled_value);

  if (formatted_value.GetLength() > 3) {
    temporary_text = formatted_value.Left(3);
    formatted_value = temporary_text;
    *text_output += formatted_value;
  }
}

DWORD64 CEHelper::MakeDword64(DWORD low, DWORD high) {
  DWORD64 byte_count = high;
  byte_count = byte_count << 32;
  byte_count |= low;
  return byte_count;
}

BOOL CEHelper::GetHexFromText(LPCSTR text, DWORD bytes, DWORD& output) {
  BYTE character;
  output = 0;
  DWORD multiplier = 0x10;
  multiplier <<= ((bytes - 1) * 8);
  do {
    character = *text;
    if ((character < 48) || (character > 102) || ((character > 57) && (character < 65)) || ((character > 70) && (character < 97))) {
      return FALSE;
    }
    character -= 48;
    if (character > 9) {
      character &= (~32);
      character -= 7;
    }
    output = output + (character * multiplier);
    multiplier >>= 4;
    text++;
  } while (multiplier > 0);
  return TRUE;
}

BOOL CEHelper::GetHexFromText(LPCWSTR text, DWORD bytes, DWORD& output) {
  TCHAR character;
  output = 0;
  DWORD multiplier = 0x10;
  multiplier <<= ((bytes - 1) * 8);
  do {
    character = *text;
    if ((character < 48) || (character > 102) || ((character > 57) && (character < 65)) || ((character > 70) && (character < 97))) {
      return FALSE;
    }
    character -= 48;
    if (character > 9) {
      character &= (~32);
      character -= 7;
    }
    output = output + (character * multiplier);
    multiplier >>= 4;
    text++;
  } while (multiplier > 0);
  return TRUE;
}

BOOL CEHelper::GetTextFromHex(CString* text_output, DWORD bytes, DWORD input) {
  BYTE character;
  DWORD value, mask = 0xF0;
  text_output->Empty();
  bytes <<= 1;
  mask <<= ((bytes - 2) * 4);
  for (; bytes > 0; bytes--) {
    value = input & mask;
    value >>= ((bytes - 1) * 4);
    character = LOBYTE(value);
    character += 48;
    if (character > 57) {
      character += 7;
    }
    *text_output += TCHAR(character);
    mask >>= 0x04;
  }
  return TRUE;
}

void CEHelper::PN(DWORD number) {
  CString text;
  text.Format(_T( "%d" ), number);
  AfxMessageBox(text);
}

void CEHelper::PrintArray(std::vector<CString>* text_output) {
  CString text;
  for (int cnt = 0; cnt < text_output->size(); cnt++) {
    text += (*text_output)[cnt];
    text += _T( "\r\n" );
  }
  AfxMessageBox(text);
}

BOOL CEHelper::CompareStringsByMask(CString* text_output, LPCWSTR mask, BOOL no_case) {
  BOOL result = FALSE;
  TCHAR source_character, mask_character;
  DWORD length_src = text_output->GetLength();
  DWORD length_mask = DWORD(_tcslen(mask));
  if (length_src >= length_mask) {
    length_src = length_mask;
  } else {
    return result;
  }
  for (DWORD iter = 0; iter < length_src; iter++) {
    result = FALSE;
    source_character = text_output->GetAt(iter);
    if (mask[iter] == 42) {
      result = TRUE;
      continue;
    }
    if (mask[iter] == 35) {
      if (source_character < 48 || source_character > 57) {
        break;
      } else {
        result = TRUE;
        continue;
      }
    }
    if (no_case) {
      mask_character = BYTE(mask[iter] & 32);
      source_character |= mask_character;
    }
    if (source_character != mask[iter]) {
      break;
    }

    result = TRUE;
  }
  return result;
}

void CEHelper::DeleteForceSpaces(CString* text_output) {
  while (text_output->GetLength() > 0) {
    if (text_output->GetAt(0) == 32) {
      text_output->Delete(0);
    } else {
      break;
    }
  };
}

void CEHelper::DeleteBackwardSpaces(CString* text_output) {
  int cnt = text_output->GetLength();
  while (cnt > 0) {
    if (text_output->GetAt(cnt - 1) == 32) {
      text_output->Delete(cnt - 1);
      cnt--;
    } else {
      break;
    }
  };
}

BOOL CEHelper::GetProfileBinary(LPCWSTR section, LPCWSTR value, LPBYTE data, UINT bytes) {
  UINT allocated_size = 0;
  LPBYTE allocated = nullptr;
  if (!AfxGetApp()->GetProfileBinary(section, value, &allocated, &allocated_size))
    return FALSE;
  std::unique_ptr<BYTE[]> buffer(allocated);
  if (!data || allocated_size == 0 || allocated_size != bytes)
    return FALSE;
  memcpy(data, buffer.get(), allocated_size);
  return TRUE;
}
