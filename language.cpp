// Document modified at : Saturday, May 15, 2010 1:33:18 AM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"
#include <algorithm>

#include "language.h"
#include "CEFile.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

Language::Language( LPCWSTR lp_strPath )
{
  if ( lp_strPath != NULL )
  {
    m_csLanguagePath = lp_strPath;
  }
  m_boolLoaded = FALSE;
}

Language::~Language()
{}

BOOL Language::LoadLanguage() {
  if (m_boolLoaded) {
    return TRUE;
  }
  CEFile file;
  if (!file.Open(m_csLanguagePath, CEFile::eModeRead)) {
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
  m_csLanguageName = text_lines[0];
  std::vector<ELanguageLine> parsed_lines;
  parsed_lines.reserve(text_lines.size());
  for (const CString& text : text_lines) {
    ELanguageLine line;
    if (ParseLine(text, line.m_byteHigh, line.m_byteLow)) {
      line.m_csData = text.Mid(7);
      parsed_lines.push_back(std::move(line));
    }
  }
  std::vector<std::pair<WORD, size_t>> index;
  index.reserve(parsed_lines.size());
  for (size_t i = 0; i < parsed_lines.size(); ++i) {
    const auto& line = parsed_lines[i];
    index.push_back(std::make_pair(static_cast<WORD>((line.m_byteHigh << 8) | line.m_byteLow), i));
  }
  // The original index breaks duplicate-ID ties, keeping the first file entry.
  std::sort(index.begin(), index.end());
  lines_.swap(parsed_lines);
  line_index_.swap(index);
  m_boolLoaded = TRUE;
  return TRUE;
}

BOOL Language::UnloadLanguage()
{
  BOOL result = FALSE;
  lines_.clear();
  line_index_.clear();
  m_boolLoaded = FALSE;
  return result;
}

int Language::MakeArrayOfLines( std::vector<CString>* lp_csaLineArray, LPCWSTR lp_strText, DWORD l_dwordSizeInBytes )
{
  CString l_csLine;
  TCHAR l_tChar;
  DWORD l_dwordSize = l_dwordSizeInBytes / sizeof( TCHAR );
  for ( DWORD l_dwordTemp = 0; l_dwordTemp < l_dwordSize; l_dwordTemp++ )
  {
    l_tChar = lp_strText[ l_dwordTemp ];
    if ( l_tChar > 31 )
    {
      l_csLine += l_tChar;
    }
    if ( l_tChar == 10 )
    {
      if ( !l_csLine.IsEmpty())
      {
        lp_csaLineArray->push_back( l_csLine );
        l_csLine.Empty();
      }
    }
  }
  if ( l_csLine.IsEmpty() == FALSE )
  {
    lp_csaLineArray->push_back( l_csLine );
  }
  return static_cast< int >( lp_csaLineArray->size());
}

int Language::GetLinesCount()
{
  return static_cast< int >( lines_.size());
}

BOOL Language::GetString(const BYTE high, const BYTE low, CString* result) {
  const WORD key = static_cast<WORD>((high << 8) | low);
  const auto found = std::lower_bound(line_index_.begin(), line_index_.end(), std::make_pair(key, size_t(0)));
  if (found == line_index_.end() || found->first != key) {
    return FALSE;
  }
  *result = lines_[found->second].m_csData;
  return TRUE;
}

BYTE Language::GetArray( const BYTE l_byteHigh, CMenu* lp_cMenu, std::vector<CString>* lp_csResultArray )
{
  BYTE l_byteItemsAdded = 0;
  UINT	l_uintMenuFlag;
  ELanguageLine* lp_stLanguageLine;
  if ( lp_csResultArray != NULL )
  {
    lp_csResultArray->clear();
  }
  for ( size_t l_intIter = 0; l_intIter < lines_.size(); l_intIter++ )
  {
    lp_stLanguageLine = &lines_[l_intIter];
    if ( lp_stLanguageLine->m_byteHigh == l_byteHigh )
    {
      if ( lp_csResultArray != NULL )
      {
        lp_csResultArray->push_back( lp_stLanguageLine->m_csData );
      }
      else
      {
        l_uintMenuFlag = MF_STRING;
        if ( lp_stLanguageLine->m_csData.CompareNoCase( _T( "%" )) == 0 )
        {
          l_uintMenuFlag = MF_SEPARATOR;
        }
        if ( lp_stLanguageLine->m_byteLow != 0 )
        {
          lp_cMenu->AppendMenu( l_uintMenuFlag, lp_stLanguageLine->m_byteLow, lp_stLanguageLine->m_csData );
        }
        else
        {
          l_byteItemsAdded--;
        }
      }
      l_byteItemsAdded++;
    }
    else if ( l_byteItemsAdded > 0 )
    {
      break;
    }
  }
  return l_byteItemsAdded;
}

BOOL Language::HexTextToInt( LPCWSTR lp_strHexText, DWORD& l_dwordOutput, DWORD l_dwordDigits )
{
  BOOL result = FALSE;

  DWORD l_dwordTextLength = _tcslen( lp_strHexText );
  if ( l_dwordTextLength > 0 )
  {

    TCHAR l_tcharChar;
    l_dwordOutput = 0;
    DWORD l_dwordIndex;
    DWORD l_dwordMultiplier = 0x01;

    if ( l_dwordDigits == 0 )
    {
      for ( l_dwordIndex = 0; l_dwordIndex < l_dwordTextLength; l_dwordIndex++ )
      {
        l_tcharChar = lp_strHexText[ l_dwordIndex ];
        if (( l_tcharChar < 48 ) || ( l_tcharChar > 102 ) || (( l_tcharChar > 57 ) && ( l_tcharChar < 65 )) || (( l_tcharChar > 70 ) && ( l_tcharChar < 97 )))
        {
          break;
        }
        else
        {
          l_dwordDigits++;
        }
      }
    }
    else
    {
      // to get the number of octo
      l_dwordDigits <<= 1;
    }

    if ( l_dwordDigits > 0 )
    {
      l_dwordDigits--;
      l_dwordDigits <<= 2;
      l_dwordMultiplier <<= l_dwordDigits;
      l_dwordIndex = 0;

      result = TRUE;

      do
      {
        l_tcharChar = lp_strHexText[ l_dwordIndex ];
        if (( l_tcharChar < 48 ) || ( l_tcharChar > 102 ) || (( l_tcharChar > 57 ) && ( l_tcharChar < 65 )) || (( l_tcharChar > 70 ) && ( l_tcharChar < 97 )))
        {
          result = FALSE;
          break;
        }

        l_tcharChar -= 48;
        if ( l_tcharChar > 9 )
        {
          l_tcharChar &= ( ~32 );
          l_tcharChar -= 7;
        }
        l_dwordOutput += ( l_tcharChar * l_dwordMultiplier );
        l_dwordMultiplier >>= 4;
        l_dwordIndex++;
      } while ( l_dwordMultiplier > 0 );
    }
  }

  return result;
}

BOOL Language::ParseLine( LPCWSTR lp_strDataLine, BYTE& l_byteHigh, BYTE& l_byteLow )
{
  DWORD l_dwordData;
  if ( _tcslen( lp_strDataLine ) < 7 )
  {
    return FALSE;
  }
  if ( !HexTextToInt( lp_strDataLine, l_dwordData, 1 ))
  {
    return FALSE;
  }
  l_byteHigh = LOBYTE( l_dwordData );
  if ( !HexTextToInt(( lp_strDataLine + 3 ), l_dwordData, 1 ))
  {
    return FALSE;
  }
  l_byteLow = LOBYTE( l_dwordData );
  return TRUE;
}

CString Language::GetName()
{
  return m_csLanguageName;
}

void Language::GetName( CString* lp_csName )
{
  *lp_csName = m_csLanguageName;
}

