// Document modified at : Monday, May 10, 2010 9:21:33 PM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include <utility>
#include <vector>

#include "language_ids.h"

class Language {
 public:

  Language(LPCWSTR path = NULL);
  ~Language();

  CString GetName();
  void GetName(CString* name);
  BOOL LoadLanguage();
  BOOL UnloadLanguage();
  BOOL GetString(const BYTE high, const BYTE low, CString* result);

  BOOL GetString(WORD id, CString* result) {
    return GetString(HIBYTE(id), LOBYTE(id), result);
  }

  BYTE GetArray(const BYTE high, CMenu* c_menu, std::vector<CString>* result_array);

 private:

  int GetLinesCount();
  BOOL ParseLine(LPCWSTR data_line, BYTE& high, BYTE& low);
  BOOL HexTextToInt(LPCWSTR hex_text, DWORD& output, DWORD digits);
  int MakeArrayOfLines(std::vector<CString>* line_array, LPCWSTR text, DWORD size_in_bytes);

  struct LineRecord {
    BYTE high;
    BYTE low;
    CString data;
  };

  BOOL loaded_;
  CString language_path_;
  CString language_name_;

  std::vector<LineRecord> lines_;
  // Sorted (language ID, line index) pairs preserve file order and first duplicates.
  std::vector<std::pair<WORD, size_t>> line_index_;
};

using LanguagePointer = Language*;
