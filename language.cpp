// Document modified at : Saturday, May 15, 2010 1:33:18 AM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"

#include "language.h"

#include <algorithm>

#include "CEFile.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

Language::Language(LPCWSTR path) {
  if (path != NULL) {
    language_path_ = path;
  }
  loaded_ = FALSE;
}

Language::~Language() {
}

BOOL Language::LoadLanguage() {
  if (loaded_) {
    return TRUE;
  }
  CEFile file;
  if (!file.Open(language_path_, CEFile::eModeRead)) {
    return FALSE;
  }
  const DWORD64 size = file.GetLength();
  if (size < 8 || size > 0xFFFFF || size % sizeof(wchar_t) != 0) {
    return FALSE;
  }
  std::vector<wchar_t> buffer(static_cast<size_t>(size / sizeof(wchar_t)) + 1, 0);
  DWORD bytes_read = 0;
  if (!file.Read(buffer.data(), static_cast<DWORD>(size), &bytes_read) || bytes_read != size || buffer[0] != 0xFEFF) {
    return FALSE;
  }
  std::vector<CString> text_lines;
  if (MakeArrayOfLines(&text_lines, buffer.data() + 1, static_cast<DWORD>(size - sizeof(wchar_t))) <= 4) {
    return FALSE;
  }
  language_name_ = text_lines[0];
  std::vector<LineRecord> parsed_lines;
  parsed_lines.reserve(text_lines.size());
  for (const CString& text : text_lines) {
    LineRecord line;
    if (ParseLine(text, line.high, line.low)) {
      line.data = text.Mid(7);
      parsed_lines.push_back(std::move(line));
    }
  }
  std::vector<std::pair<WORD, size_t>> index;
  index.reserve(parsed_lines.size());
  for (size_t i = 0; i < parsed_lines.size(); ++i) {
    const auto& line = parsed_lines[i];
    index.push_back(std::make_pair(static_cast<WORD>((line.high << 8) | line.low), i));
  }
  // The original index breaks duplicate-ID ties, keeping the first file entry.
  std::sort(index.begin(), index.end());
  lines_.swap(parsed_lines);
  line_index_.swap(index);
  loaded_ = TRUE;
  return TRUE;
}

BOOL Language::UnloadLanguage() {
  BOOL result = FALSE;
  lines_.clear();
  line_index_.clear();
  loaded_ = FALSE;
  return result;
}

int Language::MakeArrayOfLines(std::vector<CString>* line_array, LPCWSTR text, DWORD size_in_bytes) {
  CString line;
  TCHAR t_char;
  DWORD size = size_in_bytes / sizeof(TCHAR);
  for (DWORD temp = 0; temp < size; temp++) {
    t_char = text[temp];
    if (t_char > 31) {
      line += t_char;
    }
    if (t_char == 10) {
      if (!line.IsEmpty()) {
        line_array->push_back(line);
        line.Empty();
      }
    }
  }
  if (line.IsEmpty() == FALSE) {
    line_array->push_back(line);
  }
  return static_cast<int>(line_array->size());
}

int Language::GetLinesCount() {
  return static_cast<int>(lines_.size());
}

BOOL Language::GetString(const BYTE high, const BYTE low, CString* result) {
  const WORD key = static_cast<WORD>((high << 8) | low);
  const auto found = std::lower_bound(line_index_.begin(), line_index_.end(), std::make_pair(key, size_t(0)));
  if (found == line_index_.end() || found->first != key) {
    return FALSE;
  }
  *result = lines_[found->second].data;
  return TRUE;
}

BYTE Language::GetArray(const BYTE high, CMenu* c_menu, std::vector<CString>* result_array) {
  BYTE items_added = 0;
  UINT menu_flag;
  LineRecord* language_line;
  if (result_array != NULL) {
    result_array->clear();
  }
  for (size_t index = 0; index < lines_.size(); index++) {
    language_line = &lines_[index];
    if (language_line->high == high) {
      if (result_array != NULL) {
        result_array->push_back(language_line->data);
      } else {
        menu_flag = MF_STRING;
        if (language_line->data.CompareNoCase(_T( "%" )) == 0) {
          menu_flag = MF_SEPARATOR;
        }
        if (language_line->low != 0) {
          c_menu->AppendMenu(menu_flag, language_line->low, language_line->data);
        } else {
          items_added--;
        }
      }
      items_added++;
    } else if (items_added > 0) {
      break;
    }
  }
  return items_added;
}

BOOL Language::HexTextToInt(LPCWSTR hex_text, DWORD& output, DWORD digits) {
  BOOL result = FALSE;

  size_t text_length = _tcslen(hex_text);
  if (text_length > 0) {

    TCHAR character;
    output = 0;
    DWORD index;
    DWORD multiplier = 0x01;

    if (digits == 0) {
      for (index = 0; index < text_length; index++) {
        character = hex_text[index];
        if ((character < 48) || (character > 102) || ((character > 57) && (character < 65)) || ((character > 70) && (character < 97))) {
          break;
        } else {
          digits++;
        }
      }
    } else {
      // to get the number of octo
      digits <<= 1;
    }

    if (digits > 0) {
      digits--;
      digits <<= 2;
      multiplier <<= digits;
      index = 0;

      result = TRUE;

      do {
        character = hex_text[index];
        if ((character < 48) || (character > 102) || ((character > 57) && (character < 65)) || ((character > 70) && (character < 97))) {
          result = FALSE;
          break;
        }

        character -= 48;
        if (character > 9) {
          character &= (~32);
          character -= 7;
        }
        output += (character * multiplier);
        multiplier >>= 4;
        index++;
      } while (multiplier > 0);
    }
  }

  return result;
}

BOOL Language::ParseLine(LPCWSTR data_line, BYTE& high, BYTE& low) {
  DWORD language_id;
  if (_tcslen(data_line) < 7) {
    return FALSE;
  }
  if (!HexTextToInt(data_line, language_id, 1)) {
    return FALSE;
  }
  high = LOBYTE(language_id);
  if (!HexTextToInt((data_line + 3), language_id, 1)) {
    return FALSE;
  }
  low = LOBYTE(language_id);
  return TRUE;
}

CString Language::GetName() {
  return language_name_;
}

void Language::GetName(CString* name) {
  *name = language_name_;
}
