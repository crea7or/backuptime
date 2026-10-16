// Document modified at : Wednesday, May 12, 2010 11:59:02 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CEHelper.h: interface for the CEHelper class.
#pragma once

#include <vector>

class CEHelper {
 public:

  CEHelper();
  ~CEHelper();

  static void ArrayToCombo(CComboBox* combo_box, std::vector<CString>* array, std::vector<void*>* item_data = NULL, LPCWSTR select = NULL);
  static void CompleteSlash(CString* text_output);
  static void RemoveSlash(CString* text_output);
  static void RemoveForwardSlash(CString* text_output);
  static int CountTheSymbols(LPCWSTR string, TCHAR symbol);
  static void PlayBeep();
  static void GetTDFormat(CTime* time, CString* result, BOOL no_sec = FALSE);
  static void GetTimeAndDateFormat(SYSTEMTIME* system_time, LPCWSTR format_time, LPCWSTR format_date, CString* result, BOOL no_sec);
  static void GetTimeDateFormat(
      SYSTEMTIME* system_time, LPCWSTR format_time, LPCWSTR format_date, CString* result, LCTYPE time_date, BOOL no_sec);
  static void MakeTimeSizeString(CString* text_output, DWORD time);
  static BOOL GetProfileBinary(LPCWSTR section, LPCWSTR value, LPBYTE data, UINT bytes);
  static DWORD RecommendMemoryBufferSize();
  static LPBYTE AllocateBuffer(DWORD64 item_size, LPDWORD buffer_size);
  static void FreeBuffer(LPBYTE buffer);
  static void MakeBytesSizeString(CString* text_output, DWORD64 byte_count);
  static DWORD64 MakeDword64(DWORD low, DWORD high);
  static void DeleteForceSpaces(CString* text_output);
  static void DeleteBackwardSpaces(CString* text_output);
  static BOOL CompareStringsByMask(CString* text_output, LPCWSTR mask, BOOL no_case = TRUE);
  static BOOL GetHexFromText(LPCSTR text, DWORD bytes, DWORD& output);
  static BOOL GetHexFromText(LPCWSTR text, DWORD bytes, DWORD& output);
  static BOOL GetTextFromHex(CString* text_output, DWORD bytes, DWORD input);
  static BOOL WriteStringToRegistry(HKEY root_key, LPCWSTR sub_key, LPCWSTR value_name, LPCWSTR value);
  static BOOL DeleteStringFromRegistry(HKEY root_key, LPCWSTR sub_key, LPCWSTR value_name);

#ifdef _UNICODE
  static CString ASCIItoUNICODE(LPCSTR ascii);
  static LPSTR UNICODEtoASCII(CString* unicode_buffer, UINT code_page = CP_ACP);  // free string after use!
#endif

  // Debug
  static void PN(DWORD);
  static void PrintArray(std::vector<CString>* text_output);
};
