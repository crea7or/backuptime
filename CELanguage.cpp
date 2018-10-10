// Document modified at : Saturday, May 15, 2010 1:33:18 AM , by user : Pavel Sokolov , from computer : CREA7OR
// CELanguage.cpp: implementation of the CELanguage class.
#include "stdafx.h"
#include "CELanguage.h"
#include "CEFile.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

CELanguage::CELanguage( LPCTSTR lp_strPath )
{
  if ( lp_strPath != NULL )
  {
    m_csLanguagePath = lp_strPath;
  }
  m_boolLoaded = FALSE;
}

CELanguage::~CELanguage()
{}

BOOL CELanguage::LoadLanguage()
{
  while ( !m_boolLoaded )
  {
    DWORD l_dwordFileSize;
    DWORD l_dwordReadSize;
    LPBYTE	lp_byteLanguageFile;
    LPBYTE	lp_byteLanguageBuffer;
    CString l_csData;
    ELanguageLine* lp_stLanguageLine;
    CStringArray l_csaLines;
    CEFile l_ceLngFile;

    if ( !l_ceLngFile.Open( m_csLanguagePath, CEFile::eModeRead ))
    {
      break;
    }
    l_dwordFileSize = DWORD( l_ceLngFile.GetLength());
    if (( l_dwordFileSize > 0xFFFFF ) || ( l_dwordFileSize < 8 ))
    {
      break;
    }

    lp_byteLanguageFile = LPBYTE( malloc( l_dwordFileSize + 1 ));
    memset( lp_byteLanguageFile, 0, ( l_dwordFileSize + 1 ));

    lp_byteLanguageBuffer = lp_byteLanguageFile;
    if ( l_ceLngFile.Read( lp_byteLanguageFile, l_dwordFileSize, &l_dwordReadSize ))
    {
      if ( lp_byteLanguageFile[ 0 ] == 0xFF && lp_byteLanguageFile[ 1 ] == 0xFE )
      {
        lp_byteLanguageBuffer += 2;
        l_dwordFileSize -= 2;

        if ( MakeArrayOfLines( &l_csaLines, LPCTSTR( lp_byteLanguageBuffer ), l_dwordFileSize ) > 4 )
        {
          m_csLanguageName = l_csaLines.GetAt( 0 ); // First string is language name
          for ( int l_intSize = 0; l_intSize < l_csaLines.GetSize(); l_intSize++ )
          {
            lp_stLanguageLine = new  ELanguageLine;
            l_csData = l_csaLines.GetAt( l_intSize );
            if ( ParseLine( l_csData, lp_stLanguageLine->m_byteHigh, lp_stLanguageLine->m_byteLow ))
            {
              lp_stLanguageLine->m_csData = l_csData.Mid( 7, ( l_csData.GetLength() - 7 ));
              m_caLines.Add( lp_stLanguageLine );
            }
            else
            {
              delete lp_stLanguageLine;
            }
          }

          m_boolLoaded = TRUE;
        } // MakeArrayOfLines
      } // not an unicode
    }

    free( lp_byteLanguageFile );

  } // while
  return m_boolLoaded;
}

BOOL CELanguage::UnloadLanguage()
{
  BOOL l_boolResult = FALSE;
  m_caLines.SelfRemoveAll();
  m_caLines.FreeExtra();
  m_boolLoaded = FALSE;
  return l_boolResult;
}

int CELanguage::MakeArrayOfLines( CStringArray* lp_csaLineArray, LPCTSTR lp_strText, DWORD l_dwordSizeInBytes )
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
        lp_csaLineArray->Add( l_csLine );
        l_csLine.Empty();
      }
    }
  }
  if ( l_csLine.IsEmpty() == FALSE )
  {
    lp_csaLineArray->Add( l_csLine );
  }
  return static_cast< int >( lp_csaLineArray->GetSize());
}

int CELanguage::GetLinesCount()
{
  return static_cast< int >( m_caLines.GetSize());
}

BOOL CELanguage::GetString( const BYTE l_byteHigh, const BYTE l_byteLow, CString* lp_csResult )
{
  ELanguageLine* lp_stLanguageLine;
  for ( int l_intIter = 0; l_intIter < m_caLines.GetSize(); l_intIter++ )
  {
    lp_stLanguageLine = m_caLines.GetAt( l_intIter );
    if ( lp_stLanguageLine->m_byteHigh == l_byteHigh && lp_stLanguageLine->m_byteLow == l_byteLow )
    {
      *lp_csResult = LPCTSTR( lp_stLanguageLine->m_csData );
      return TRUE;
    }
  }
  return FALSE;
}

BYTE CELanguage::GetArray( const BYTE l_byteHigh, CMenu* lp_cMenu, CStringArray* lp_csResultArray )
{
  BYTE l_byteItemsAdded = 0;
  UINT	l_uintMenuFlag;
  ELanguageLine* lp_stLanguageLine;
  if ( lp_csResultArray != NULL )
  {
    lp_csResultArray->RemoveAll();
  }
  for ( int l_intIter = 0; l_intIter < m_caLines.GetSize(); l_intIter++ )
  {
    lp_stLanguageLine = m_caLines.GetAt( l_intIter );
    if ( lp_stLanguageLine->m_byteHigh == l_byteHigh )
    {
      if ( lp_csResultArray != NULL )
      {
        lp_csResultArray->Add( lp_stLanguageLine->m_csData );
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

BOOL CELanguage::HexTextToInt( LPCTSTR lp_strHexText, DWORD& l_dwordOutput, DWORD l_dwordDigits )
{
  BOOL l_boolResult = FALSE;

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

      l_boolResult = TRUE;

      do
      {
        l_tcharChar = lp_strHexText[ l_dwordIndex ];
        if (( l_tcharChar < 48 ) || ( l_tcharChar > 102 ) || (( l_tcharChar > 57 ) && ( l_tcharChar < 65 )) || (( l_tcharChar > 70 ) && ( l_tcharChar < 97 )))
        {
          l_boolResult = FALSE;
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

  return l_boolResult;
}

BOOL CELanguage::ParseLine( LPCTSTR lp_strDataLine, BYTE& l_byteHigh, BYTE& l_byteLow )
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

CString CELanguage::GetName()
{
  return m_csLanguageName;
}

void CELanguage::GetName( CString* lp_csName )
{
  *lp_csName = m_csLanguageName;
}

