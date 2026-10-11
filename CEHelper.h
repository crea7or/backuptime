// Document modified at : Wednesday, May 12, 2010 11:59:02 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CEHelper.h: interface for the CEHelper class.
#pragma once

#include <vector>

class CEHelper {
 public:

  CEHelper();
  ~CEHelper();

  static void ArrayToCombo(CComboBox* lp_ctrlComboBox,
                           std::vector<CString>* lp_csaArray,
                           std::vector<void*>* lp_ptrArray = NULL,
                           LPCWSTR lp_strSelect = NULL);
  static void CompleteSlash(CString* lp_csString);
  static void RemoveSlash(CString* lp_csString);
  static void RemoveForwardSlash(CString* lp_csString);
  static int CountTheSymbols(LPCWSTR lp_strString, TCHAR l_charSymbol);
  static void PlayBeep();
  static void GetTDFormat(CTime* lp_mfcTime, CString* lp_csResult, BOOL l_boolNoSec = FALSE);
  static void GetTimeAndDateFormat(
      SYSTEMTIME* lp_stSystemTime, LPCWSTR lp_strFormatTime, LPCWSTR lp_strFormatDate, CString* lp_csResult, BOOL l_boolNoSec);
  static void GetTimeDateFormat(SYSTEMTIME* lp_stSystemTime,
                                LPCWSTR lp_strFormatTime,
                                LPCWSTR lp_strFormatDate,
                                CString* lp_csResult,
                                LCTYPE l_ctypeTimeDate,
                                BOOL l_boolNoSec);
  static void MakeTimeSizeString(CString* lp_csString, DWORD l_dwordTime);
  static BOOL GetProfileBinary(LPCWSTR lp_strSection, LPCWSTR lp_strValue, LPBYTE lp_byteData, UINT l_uintBytes);
  static DWORD RecommendMemoryBufferSize();
  static LPBYTE AllocateBuffer(DWORD64 l_dword64ItemSize, LPDWORD lp_dwordBufferSize);
  static void FreeBuffer(LPBYTE lp_byteBuffer);
  static void MakeBytesSizeString(CString* lp_csString, DWORD64 l_dword64);
  static DWORD64 MakeDword64(DWORD l_dwordLow, DWORD l_dwordHigh);
  static void DeleteForceSpaces(CString* lp_csString);
  static void DeleteBackwardSpaces(CString* lp_csString);
  static BOOL CompareStringsByMask(CString* lp_csString, LPCWSTR lp_strMask, BOOL l_boolNoCase = TRUE);
  static BOOL GetHexFromText(LPCSTR lp_strStr, DWORD l_dwordBytes, DWORD& l_dwordOutput);
  static BOOL GetHexFromText(LPCWSTR lp_strStr, DWORD l_dwordBytes, DWORD& l_dwordOutput);
  static BOOL GetTextFromHex(CString* lp_csStr, DWORD l_dwordBytes, DWORD l_dwordInput);
  static BOOL WriteStringToRegistry(HKEY l_hRootKey, LPCWSTR lp_strSubKey, LPCWSTR lp_strValueName, LPCWSTR lp_strValue);
  static BOOL DeleteStringFromRegistry(HKEY l_hRootKey, LPCWSTR lp_strSubKey, LPCWSTR lp_strValueName);

#ifdef _UNICODE
  static CString CEHelper::ASCIItoUNICODE(LPCSTR lp_strASCII);
  static LPSTR CEHelper::UNICODEtoASCII(CString* l_csUnicode, UINT l_uCodePage = CP_ACP);  // free string after use!
#endif

  // Debug
  static void PN(DWORD);
  static void PrintArray(std::vector<CString>* lp_csString);
};
