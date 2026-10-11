// Document modified at : Wednesday, June 09, 2010 4:26:35 AM , by user : Pavel Sokolov , from computer : CREA7OR
// CEHelper.cpp: implementation of the CEHelper class.
#include "stdafx.h"

#include "CEHelper.h"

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

LPSTR CEHelper::UNICODEtoASCII(CString* lp_csUnicode, UINT l_uCodePage) {
  LPSTR lp_strNewASCII = NULL;

  int l_intSize = WideCharToMultiByte(l_uCodePage, NULL, LPCWSTR(*lp_csUnicode), lp_csUnicode->GetLength(), NULL, NULL, NULL, NULL);

  if (l_intSize > 0) {
    lp_strNewASCII = LPSTR(malloc(l_intSize + 1));
    memset(lp_strNewASCII, 0, l_intSize + 1);
    l_intSize =
        WideCharToMultiByte(l_uCodePage, NULL, LPCWSTR(*lp_csUnicode), lp_csUnicode->GetLength(), lp_strNewASCII, l_intSize, NULL, NULL);
  }

  return lp_strNewASCII;
}

#endif

void CEHelper::GetTDFormat(CTime* lp_mfcTime, CString* lp_csResult, BOOL l_boolNoSec) {
  SYSTEMTIME l_stSysTime;
  lp_mfcTime->GetAsSystemTime(l_stSysTime);
  CEHelper::GetTimeAndDateFormat(&l_stSysTime, NULL, NULL, lp_csResult, l_boolNoSec);
}

void CEHelper::GetTimeAndDateFormat(
    SYSTEMTIME* lp_stSystemTime, LPCWSTR lp_strFormatTime, LPCWSTR lp_strFormatDate, CString* lp_csResult, BOOL l_boolNoSec) {
  LCTYPE l_ctypeTimeDate = LOCALE_SSHORTDATE;
  lp_csResult->Empty();
  GetTimeDateFormat(lp_stSystemTime, lp_strFormatTime, lp_strFormatDate, lp_csResult, l_ctypeTimeDate, l_boolNoSec);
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

LPBYTE CEHelper::AllocateBuffer(DWORD64 l_dword64ItemSize, LPDWORD lp_dwordBufferSize) {
  LPBYTE lp_byteBuffer = NULL;
  *lp_dwordBufferSize = RecommendMemoryBufferSize();
  if (l_dword64ItemSize < *lp_dwordBufferSize) {
    *lp_dwordBufferSize = DWORD(l_dword64ItemSize);
  }
  lp_byteBuffer = LPBYTE(VirtualAlloc(NULL, *lp_dwordBufferSize, MEM_COMMIT, PAGE_READWRITE));
  return lp_byteBuffer;
}

void CEHelper::FreeBuffer(LPBYTE lp_byteBuffer) {
  VirtualFree(lp_byteBuffer, 0, MEM_RELEASE);
}

int CEHelper::CountTheSymbols(LPCWSTR lp_strString, TCHAR l_charSymbol) {
  int l_intResult = 0;
  int l_intSize = size_utils::CheckedSize<int>(_tcslen(lp_strString));
  if (l_intSize > 0) {
    for (int cnt = 0; cnt < l_intSize; cnt++) {
      if (lp_strString[cnt] == l_charSymbol) {
        l_intResult++;
      }
    }
  }
  return l_intResult;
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

void CEHelper::ArrayToCombo(CComboBox* lp_ctrlComboBox,
                            std::vector<CString>* lp_csaPaths,
                            std::vector<void*>* lp_ptrArray,
                            LPCWSTR lp_strSelect) {
  int l_intAdded = 0;
  CString l_csIn, l_csOut;
  for (int cnt = 0; cnt < lp_csaPaths->size(); cnt++) {
    l_intAdded = lp_ctrlComboBox->AddString((*lp_csaPaths)[cnt]);
    if (lp_ptrArray != NULL) {
      lp_ctrlComboBox->SetItemDataPtr(l_intAdded, (*lp_ptrArray)[cnt]);
    }
  }
  if (lp_strSelect != NULL) {
    lp_ctrlComboBox->SelectString(-1, lp_strSelect);
  } else {
    lp_ctrlComboBox->SetCurSel(0);
  }
}

void CEHelper::CompleteSlash(CString* lp_csString) {
  if (lp_csString->GetLength() > 1) {
    if (lp_csString->GetAt(lp_csString->GetLength() - 1) != TCHAR(92)) {
      *lp_csString += TCHAR(92);
    }
  }
}

void CEHelper::RemoveSlash(CString* lp_csString) {
  if (lp_csString->GetLength() > 1) {
    if (lp_csString->GetAt(lp_csString->GetLength() - 1) == TCHAR(92)) {
      lp_csString->Delete((lp_csString->GetLength() - 1));
    }
  }
}

void CEHelper::RemoveForwardSlash(CString* lp_csString) {
  if (lp_csString->GetLength() > 1) {
    if (lp_csString->GetAt(0) == TCHAR(92)) {
      lp_csString->Delete(0);
    }
  }
}

void CEHelper::MakeBytesSizeString(CString* lp_csString, DWORD64 l_dword64) {
  lp_csString->Empty();
  long double l_doubleValue = long double(__int64(l_dword64));
  float l_floatValue;
  CString l_csValue, l_csType = _T( " b" );
  if (l_doubleValue > 999999999999) {
    l_doubleValue /= 1099511627776;
    l_csType = _T( " Tb" );
  }
  if (l_doubleValue > 999999999) {
    l_doubleValue /= 1073741824;
    l_csType = _T( " Gb" );
  }
  if (l_doubleValue > 999999) {
    l_doubleValue /= 1048576;
    l_csType = _T( " Mb" );
  }
  if (l_doubleValue > 999) {
    l_doubleValue /= 1024;
    l_csType = _T( " Kb" );
  }
  l_floatValue = float(l_doubleValue);
  l_csValue.Format(_T( "%f" ), l_floatValue);
  if (l_csValue.GetLength() > 5) {
    l_csValue = l_csValue.Left(5);
  }
  l_csValue += l_csType;
  *lp_csString = l_csValue;
}

void CEHelper::MakeTimeSizeString(CString* lp_csString, DWORD l_dwordTime) {
  lp_csString->Empty();
  DWORD l_dwordSec = l_dwordTime / 1000;
  DWORD l_dwordVal;
  CString l_csValue, l_csTmp;
  if (l_dwordSec > 3600) {
    l_dwordVal = l_dwordSec / 3600;
    l_dwordSec = l_dwordSec - (l_dwordVal * 3600);
    l_csValue.Format(_T( "%d:" ), l_dwordVal);
    *lp_csString += l_csValue;
  }

  if ((l_dwordSec > 60) || (l_csValue.IsEmpty() == FALSE)) {
    l_dwordVal = l_dwordSec / 60;
    l_dwordSec = l_dwordSec - (l_dwordVal * 60);
    l_csValue.Format(_T( "%d:" ), l_dwordVal);
    *lp_csString += l_csValue;
  }

  l_csValue.Format(_T( "%d" ), l_dwordSec);
  *lp_csString += l_csValue;
  float l_fl = float(l_dwordTime - ((l_dwordTime / 1000) * 1000));
  l_csValue.Format(_T( ".%f" ), l_fl);

  if (l_csValue.GetLength() > 3) {
    l_csTmp = l_csValue.Left(3);
    l_csValue = l_csTmp;
    *lp_csString += l_csValue;
  }
}

DWORD64 CEHelper::MakeDword64(DWORD l_dwordLow, DWORD l_dwordHigh) {
  DWORD64 l_dword64 = l_dwordHigh;
  l_dword64 = l_dword64 << 32;
  l_dword64 |= l_dwordLow;
  return l_dword64;
}

BOOL CEHelper::GetHexFromText(LPCSTR lp_strStr, DWORD l_dwordBytes, DWORD& l_dwordOutput) {
  BYTE l_tcharChar;
  l_dwordOutput = 0;
  DWORD l_dwordMult = 0x10;
  l_dwordMult <<= ((l_dwordBytes - 1) * 8);
  do {
    l_tcharChar = *lp_strStr;
    if ((l_tcharChar < 48) || (l_tcharChar > 102) || ((l_tcharChar > 57) && (l_tcharChar < 65)) ||
        ((l_tcharChar > 70) && (l_tcharChar < 97))) {
      return FALSE;
    }
    l_tcharChar -= 48;
    if (l_tcharChar > 9) {
      l_tcharChar &= (~32);
      l_tcharChar -= 7;
    }
    l_dwordOutput = l_dwordOutput + (l_tcharChar * l_dwordMult);
    l_dwordMult >>= 4;
    lp_strStr++;
  } while (l_dwordMult > 0);
  return TRUE;
}

BOOL CEHelper::GetHexFromText(LPCWSTR lp_strStr, DWORD l_dwordBytes, DWORD& l_dwordOutput) {
  TCHAR l_tcharChar;
  l_dwordOutput = 0;
  DWORD l_dwordMult = 0x10;
  l_dwordMult <<= ((l_dwordBytes - 1) * 8);
  do {
    l_tcharChar = *lp_strStr;
    if ((l_tcharChar < 48) || (l_tcharChar > 102) || ((l_tcharChar > 57) && (l_tcharChar < 65)) ||
        ((l_tcharChar > 70) && (l_tcharChar < 97))) {
      return FALSE;
    }
    l_tcharChar -= 48;
    if (l_tcharChar > 9) {
      l_tcharChar &= (~32);
      l_tcharChar -= 7;
    }
    l_dwordOutput = l_dwordOutput + (l_tcharChar * l_dwordMult);
    l_dwordMult >>= 4;
    lp_strStr++;
  } while (l_dwordMult > 0);
  return TRUE;
}

BOOL CEHelper::GetTextFromHex(CString* lp_csStr, DWORD l_dwordBytes, DWORD l_dwordInput) {
  BYTE l_tcharChar;
  DWORD l_dwordValue, l_dwordMask = 0xF0;
  lp_csStr->Empty();
  l_dwordBytes <<= 1;
  l_dwordMask <<= ((l_dwordBytes - 2) * 4);
  for (; l_dwordBytes > 0; l_dwordBytes--) {
    l_dwordValue = l_dwordInput & l_dwordMask;
    l_dwordValue >>= ((l_dwordBytes - 1) * 4);
    l_tcharChar = LOBYTE(l_dwordValue);
    l_tcharChar += 48;
    if (l_tcharChar > 57) {
      l_tcharChar += 7;
    }
    *lp_csStr += TCHAR(l_tcharChar);
    l_dwordMask >>= 0x04;
  }
  return TRUE;
}

void CEHelper::PN(DWORD l_dwordNumber) {
  CString l_csString;
  l_csString.Format(_T( "%d" ), l_dwordNumber);
  AfxMessageBox(l_csString);
}

void CEHelper::PrintArray(std::vector<CString>* lp_csString) {
  CString l_csString;
  for (int cnt = 0; cnt < lp_csString->size(); cnt++) {
    l_csString += (*lp_csString)[cnt];
    l_csString += _T( "\r\n" );
  }
  AfxMessageBox(l_csString);
}

BOOL CEHelper::CompareStringsByMask(CString* lp_csString, LPCWSTR lp_strMask, BOOL l_boolNoCase) {
  BOOL result = FALSE;
  TCHAR l_tcharCharSrc, l_tcharMask;
  DWORD l_dwordLengthSrc = lp_csString->GetLength();
  DWORD l_dwordLengthMask = DWORD(_tcslen(lp_strMask));
  if (l_dwordLengthSrc >= l_dwordLengthMask) {
    l_dwordLengthSrc = l_dwordLengthMask;
  } else {
    return result;
  }
  for (DWORD l_dwordIter = 0; l_dwordIter < l_dwordLengthSrc; l_dwordIter++) {
    result = FALSE;
    l_tcharCharSrc = lp_csString->GetAt(l_dwordIter);
    if (lp_strMask[l_dwordIter] == 42) {
      result = TRUE;
      continue;
    }
    if (lp_strMask[l_dwordIter] == 35) {
      if (l_tcharCharSrc < 48 || l_tcharCharSrc > 57) {
        break;
      } else {
        result = TRUE;
        continue;
      }
    }
    if (l_boolNoCase) {
      l_tcharMask = BYTE(lp_strMask[l_dwordIter] & 32);
      l_tcharCharSrc |= l_tcharMask;
    }
    if (l_tcharCharSrc != lp_strMask[l_dwordIter]) {
      break;
    }

    result = TRUE;
  }
  return result;
}

void CEHelper::DeleteForceSpaces(CString* lp_csString) {
  while (lp_csString->GetLength() > 0) {
    if (lp_csString->GetAt(0) == 32) {
      lp_csString->Delete(0);
    } else {
      break;
    }
  };
}

void CEHelper::DeleteBackwardSpaces(CString* lp_csString) {
  int cnt = lp_csString->GetLength();
  while (cnt > 0) {
    if (lp_csString->GetAt(cnt) == 32) {
      lp_csString->Delete(cnt);
      cnt--;
    } else {
      break;
    }
  };
}

BOOL CEHelper::GetProfileBinary(LPCWSTR lp_strSection, LPCWSTR lp_strValue, LPBYTE lp_byteData, UINT l_uintBytes) {
  BOOL result = FALSE;
  UINT l_uintAllocatedSize;
  LPBYTE lp_byteAllocatedBuffer;
  if (AfxGetApp()->GetProfileBinary(lp_strSection, lp_strValue, &lp_byteAllocatedBuffer, &l_uintAllocatedSize) == TRUE) {
    if (l_uintAllocatedSize > 0) {
      if (l_uintAllocatedSize > l_uintBytes) {
        l_uintAllocatedSize = l_uintBytes;
      }
      memcpy(LPVOID(lp_byteData), lp_byteAllocatedBuffer, l_uintAllocatedSize);
      delete[] lp_byteAllocatedBuffer;
      result = TRUE;
    }
  }
  return result;
}
