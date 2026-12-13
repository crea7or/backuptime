// Document modified at : Monday, May 10, 2010 9:21:33 PM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

class Language
{
public:
  Language( LPCWSTR lp_strPath = NULL );
  ~Language();

  CString GetName();
  void GetName( CString* lp_csName );
  BOOL LoadLanguage();
  BOOL UnloadLanguage();
  BOOL GetString( const BYTE l_byteHigh, const BYTE l_byteLow, CString* lp_csResult );
  BYTE GetArray( const BYTE l_byteHigh, CMenu* lp_cMenu, CStringArray* lp_csResultArray );

private:

  int GetLinesCount();
  BOOL ParseLine( LPCWSTR lp_strDataLine, BYTE& l_byteHigh, BYTE& l_byteLow );
  BOOL HexTextToInt( LPCWSTR lp_strHexText, DWORD& l_dwordOutput, DWORD l_dwordDigits );
  int MakeArrayOfLines( CStringArray* lp_csaLineArray, LPCWSTR lp_strText, DWORD l_dwordSizeInBytes );

  struct ELanguageLine
  {
    BYTE m_byteHigh;
    BYTE m_byteLow;
    CString m_csData;
  };

  BOOL m_boolLoaded;
  CString	m_csLanguagePath;
  CString	m_csLanguageName;

  CEOArray < ELanguageLine* > m_caLines;
};

typedef Language* LPLANGUAGE;

