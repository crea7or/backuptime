// Document modified at : Wednesday, June 09, 2010 4:26:35 AM , by user : Pavel Sokolov , from computer : CREA7OR
// CEHelper.cpp: implementation of the CEHelper class.
#include "stdafx.h"
#include "CEHelper.h"
//#include <Shlobj.h>

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

CEHelper::CEHelper()
{}

CEHelper::~CEHelper()
{}

#ifdef _UNICODE
CString CEHelper::ASCIItoUNICODE( LPCSTR lp_strASCII )
{
  CString l_csWide;

  int l_intSize = MultiByteToWideChar( CP_ACP, NULL, lp_strASCII, strlen( lp_strASCII ), NULL, NULL );

  if ( l_intSize > 0 )
  {
    l_intSize = MultiByteToWideChar( CP_ACP, NULL, lp_strASCII, strlen( lp_strASCII ), l_csWide.GetBufferSetLength( l_intSize ), l_intSize );
    l_csWide.ReleaseBuffer();
  }

  return l_csWide;
}

LPSTR CEHelper::UNICODEtoASCII( CString* lp_csUnicode, UINT l_uCodePage )
{
  LPSTR lp_strNewASCII = NULL;

  int l_intSize = WideCharToMultiByte( l_uCodePage, NULL, LPCWSTR( *lp_csUnicode ), lp_csUnicode->GetLength(), NULL, NULL, NULL, NULL );

  if ( l_intSize > 0 )
  {
    lp_strNewASCII = LPSTR( malloc( l_intSize + 1 ));
    memset( lp_strNewASCII, 0, l_intSize + 1 );
    l_intSize = WideCharToMultiByte( l_uCodePage, NULL, LPCWSTR( *lp_csUnicode ), lp_csUnicode->GetLength(), lp_strNewASCII, l_intSize, NULL, NULL );
  }

  return lp_strNewASCII;
}

#endif


// CreateLink - uses the Shell's IShellLink and IPersistFile interfaces
//   to create and store a shortcut to the specified object.
// Returns the result of calling the member functions of the interfaces.
// lpszPathObj - address of a buffer containing the path of the object.
// lpszPathLink - address of a buffer containing the path where the
//   Shell link is to be stored.
// lpszDesc - address of a buffer containing the description of the
//   Shell link.
/*
HRESULT CEHelper::CreateShortcutLink( LPCWSTR lpszPathObj, LPCWSTR lpszPathLink, LPCWSTR lpszDesc )
{
    HRESULT hres;
    IShellLink* psl;

    // Get a pointer to the IShellLink interface.
    hres = CoCreateInstance( CLSID_ShellLink, NULL, CLSCTX_INPROC_SERVER, IID_IShellLink, ( LPVOID * ) &psl );
    if ( SUCCEEDED( hres ))
  {
        IPersistFile* ppf;

        // Set the path to the shortcut target and add the
        // description.
        psl->SetPath( lpszPathObj );
        psl->SetDescription( lpszDesc );

    // Query IShellLink for the IPersistFile interface for saving the
    // shortcut in persistent storage.
        hres = psl->QueryInterface( &IID_IPersistFile, ( LPVOID* )&ppf );

        if ( SUCCEEDED( hres ))
    {
            // Save the link by calling IPersistFile::Save.
            hres = ppf->Save( lpszPathLink, TRUE );
            ppf->Release();
        }
        psl->Release();
    }
    return hres;
} */

void CEHelper::GetTDFormat( CTime* lp_mfcTime, CString* lp_csResult, BOOL l_boolNoSec )
{
  SYSTEMTIME l_stSysTime;
  lp_mfcTime->GetAsSystemTime( l_stSysTime );
  CEHelper::GetTimeAndDateFormat( &l_stSysTime, NULL, NULL, lp_csResult, l_boolNoSec );
}

void CEHelper::GetTimeAndDateFormat( SYSTEMTIME* lp_stSystemTime, LPCTSTR lp_strFormatTime, LPCTSTR lp_strFormatDate, CString* lp_csResult, BOOL l_boolNoSec )
{
  LCTYPE l_ctypeTimeDate = LOCALE_SSHORTDATE;
  lp_csResult->Empty();
  GetTimeDateFormat( lp_stSystemTime, lp_strFormatTime, lp_strFormatDate, lp_csResult, l_ctypeTimeDate, l_boolNoSec );
}


void CEHelper::GetTimeDateFormat( SYSTEMTIME* lp_stSystemTime, LPCTSTR lp_strFormatTime, LPCTSTR lp_strFormatDate, CString* lp_csResult, LCTYPE l_ctypeTimeDate, BOOL l_boolNoSec )
{
  TCHAR* lp_tcharString;
  TCHAR* lp_tcharDateTimeFormat = NULL;
  int l_intBufferSize;
  DWORD l_dwordTimeFlags = 0;
  if ( l_boolNoSec )
  {
    l_dwordTimeFlags = TIME_NOSECONDS;
  }

  // Date gettings
  if ( lp_strFormatDate == NULL )
  {
    int l_intSize;
    l_intSize = GetLocaleInfo( LOCALE_SYSTEM_DEFAULT, l_ctypeTimeDate, NULL, 0 );
    if ( l_intSize > 0 )
    {
      lp_tcharDateTimeFormat = ( TCHAR* )malloc( l_intSize * sizeof( TCHAR ));
      GetLocaleInfo( LOCALE_SYSTEM_DEFAULT, l_ctypeTimeDate, lp_tcharDateTimeFormat, l_intSize );
      lp_strFormatDate = lp_tcharDateTimeFormat;
    }
  }

  if ( lp_strFormatDate != NULL )
  {
    l_intBufferSize = GetDateFormat( LOCALE_SYSTEM_DEFAULT, 0, lp_stSystemTime, lp_strFormatDate, NULL, 0 );
    if ( l_intBufferSize > 0 )
    {
      lp_tcharString = ( TCHAR* )malloc( l_intBufferSize * sizeof( TCHAR ));
      GetDateFormat( LOCALE_SYSTEM_DEFAULT, 0, lp_stSystemTime, lp_strFormatDate, lp_tcharString, l_intBufferSize );
      *lp_csResult += lp_tcharString;
      free( lp_tcharString );
    }
  }
  if ( lp_tcharDateTimeFormat != NULL )
  {
    free( lp_tcharDateTimeFormat );
    lp_tcharDateTimeFormat = NULL;
  }


  // Time gettings
  if ( lp_strFormatTime == NULL )
  {
    int l_intSize;
    l_intSize = GetLocaleInfo( LOCALE_SYSTEM_DEFAULT, LOCALE_SLONGDATE, NULL, 0 );
    if ( l_intSize > 0 )
    {
      lp_tcharDateTimeFormat = ( TCHAR* )malloc( l_intSize * sizeof( TCHAR ));
      GetLocaleInfo( LOCALE_SYSTEM_DEFAULT, LOCALE_STIMEFORMAT, lp_tcharDateTimeFormat, l_intSize );
      lp_strFormatTime = lp_tcharDateTimeFormat;
    }
  }
  if ( lp_strFormatTime != NULL )
  {
    if ( !lp_csResult->IsEmpty())
    {
      *lp_csResult += TCHAR( 0x20 );
    }
    l_intBufferSize = GetTimeFormat( LOCALE_SYSTEM_DEFAULT, l_dwordTimeFlags, lp_stSystemTime, lp_strFormatTime, NULL, 0 );
    if ( l_intBufferSize > 0 )
    {
      lp_tcharString = ( TCHAR* )malloc( l_intBufferSize * sizeof( TCHAR ));
      GetTimeFormat( LOCALE_SYSTEM_DEFAULT, l_dwordTimeFlags, lp_stSystemTime, lp_strFormatTime, lp_tcharString, l_intBufferSize );
      *lp_csResult += lp_tcharString;
      free( lp_tcharString );
    }
  }
  if ( lp_tcharDateTimeFormat != NULL )
  {
    free( lp_tcharDateTimeFormat );
    lp_tcharDateTimeFormat = NULL;
  }
}



DWORD CEHelper::RecommendMemoryBufferSize()
{
  MEMORYSTATUS l_stMemStat;
  GlobalMemoryStatus( &l_stMemStat );
  DWORD l_dwordBufferSize = l_stMemStat.dwAvailPhys / 10;
  if ( l_dwordBufferSize < 16384 )
  {
    l_dwordBufferSize = 16384;
  }

  return l_dwordBufferSize;
}

LPBYTE CEHelper::AllocateBuffer( DWORD64 l_dword64ItemSize, LPDWORD lp_dwordBufferSize )
{
  LPBYTE lp_byteBuffer = NULL;
  *lp_dwordBufferSize = RecommendMemoryBufferSize();
  if ( l_dword64ItemSize < *lp_dwordBufferSize )
  {
    *lp_dwordBufferSize = DWORD( l_dword64ItemSize );
  }
  lp_byteBuffer = LPBYTE( VirtualAlloc( NULL, *lp_dwordBufferSize, MEM_COMMIT, PAGE_READWRITE ));
  return lp_byteBuffer;
}

void CEHelper::FreeBuffer( LPBYTE lp_byteBuffer )
{
  VirtualFree( lp_byteBuffer, 0, MEM_RELEASE );
}

//GetProcAddresses
//Argument1: hLibrary - Handle for the Library Loaded
//Argument2: lpszLibrary - Library to Load
//Argument3: nCount - Number of functions to load
//[Arguments Format]
//Argument4: Function Address - Function address we want to store
//Argument5: Function Name -  Name of the function we want
//[Repeat Format]
//
//Returns: FALSE if failure
//Returns: TRUE if successful
/*BOOL GetProcAddresses( HINSTANCE *hLibrary, LPCSTR lpszLibrary, INT nCount, ... )
{
    va_list va;
    va_start( va, nCount );

    if (( *hLibrary = LoadLibrary( lpszLibrary ))
        != NULL )
    {
        FARPROC * lpfProcFunction = NULL;
        LPSTR lpszFuncName = NULL;
        INT nIdxCount = 0;
        while ( nIdxCount < nCount )
        {
            lpfProcFunction = va_arg( va, FARPROC* );
            lpszFuncName = va_arg( va, LPSTR );
            if (( *lpfProcFunction =
                GetProcAddress( *hLibrary,
                    lpszFuncName )) == NULL )
            {
                lpfProcFunction = NULL;
                return FALSE;
            }
            nIdxCount++;
        }
    }
    else
    {
        va_end( va );
        return FALSE;
    }
    va_end( va );
    return TRUE;
}
*/

int CEHelper::CountTheSymbols( LPCTSTR lp_strString, TCHAR l_charSymbol )
{
  int l_intResult = 0;
  int l_intSize = _tcslen( lp_strString );
  if ( l_intSize > 0 )
  {
    for ( int l_intCnt = 0; l_intCnt < l_intSize; l_intCnt++ )
    {
      if ( lp_strString[ l_intCnt ] == l_charSymbol )
      {
        l_intResult++;
      }
    }
  }
  return l_intResult;
}


void CEHelper::PlayBeep()
{
  // NT system check
  OSVERSIONINFO l_stOSVersionInfo;
  l_stOSVersionInfo.dwOSVersionInfoSize = sizeof( OSVERSIONINFO );
  VERIFY( GetVersionEx( &l_stOSVersionInfo ));
  if ( l_stOSVersionInfo.dwPlatformId == VER_PLATFORM_WIN32_NT )
  {
    Beep( 1000, 500 );
  }
  else
  {
    for ( int l_intCnt = 0; l_intCnt < 500; l_intCnt++ )
    {
      Beep( 0, 0 );
    }
  }
}

void CEHelper::WriteStringToRegistry( HKEY l_hRootKey, LPCTSTR lp_strSubKey, LPCTSTR lp_strValueName, LPCTSTR lp_strValue )
{
  HKEY l_hOpenKey = NULL;
  RegOpenKeyEx( l_hRootKey, lp_strSubKey, 0, KEY_WRITE | KEY_SET_VALUE, &l_hOpenKey );
  RegSetValueEx( l_hOpenKey, lp_strValueName, NULL, REG_SZ, LPBYTE( lp_strValue ), _tcslen( lp_strValue ) * sizeof( TCHAR ));
  RegCloseKey( l_hOpenKey );
}

void CEHelper::DeleteStringFromRegistry( HKEY l_hRootKey, LPCTSTR lp_strSubKey, LPCTSTR lp_strValueName )
{
  HKEY l_hOpenKey = NULL;
  if ( RegOpenKeyEx( l_hRootKey, lp_strSubKey, 0, KEY_WRITE | KEY_SET_VALUE, &l_hOpenKey ) == ERROR_SUCCESS )
  {
    RegDeleteValue( l_hOpenKey, lp_strValueName );
  }
  RegCloseKey( l_hOpenKey );
}


/*
BOOL CEHelper::GetFileName( CString *lp_csFile , CString* lp_csName , CString *lp_csPath )
{
  BOOL l_boolResult = FALSE;
  CString l_csExt;
  DWORD l_dwordLength = lp_csFile->GetLength();
  LPTSTR lp_strName = new TCHAR[ _MAX_FNAME ];
  LPTSTR lp_strExt = new TCHAR[ _MAX_EXT ];
  _tsplitpath( *lp_csFile , NULL, NULL , lp_strName , lp_strExt );
  *lp_csName = LPCTSTR ( lp_strName );
  l_csExt = LPCTSTR ( lp_strExt );
  delete lp_strName;
  delete lp_strExt;
  if ( lp_csName->GetLength() > 0 )
  {
    l_boolResult = TRUE;
    if ( lp_csPath != NULL )
    {
      DWORD l_dwordSize = lp_csName->GetLength();
      if ( l_csExt.GetLength() > 0 )
      {
        l_dwordSize += l_csExt.GetLength();
        l_dwordSize ++;
      }
      *lp_csPath = lp_csFile->Mid( 0  , ( l_dwordLength - l_dwordSize ));
    }
  }
  return l_boolResult;
}
*/


void CEHelper::ArrayToCombo( CComboBox* lp_ctrlComboBox, CStringArray* lp_csaPaths, CPtrArray* lp_ptrArray, LPCTSTR lp_strSelect )
{
  int l_intAdded = 0;
  CString l_csIn, l_csOut;
  for ( int l_intCnt = 0; l_intCnt < lp_csaPaths->GetSize(); l_intCnt++ )
  {
    l_intAdded = lp_ctrlComboBox->AddString( lp_csaPaths->GetAt( l_intCnt ));
    if ( lp_ptrArray != NULL )
    {
      lp_ctrlComboBox->SetItemDataPtr( l_intAdded, lp_ptrArray->GetAt( l_intCnt ));
    }
  }
  if ( lp_strSelect != NULL )
  {
    lp_ctrlComboBox->SelectString( -1, lp_strSelect );
  }
  else
  {
    lp_ctrlComboBox->SetCurSel( 0 );
  }
}

/*void CEHelper::ArrayPtrToCombo( CComboBox* lp_ctrlComboBox , CPrtArray* lp_ptrArray )
{
  int l_intAdded = 0;
  CString l_csIn, l_csOut;
  for ( int l_intCnt = 0;  l_intCnt < lp_ctrlComboBox->GetCount();  l_intCnt++ )
  {
    lp_ctrlComboBox->SetItemDataPtr( l_intCnt , lp_ptrArray->GetAt( l_intCnt ));
  }
}*/

void CEHelper::CompleteSlash( CString* lp_csString )
{
  if ( lp_csString->GetLength() > 1 )
  {
    if ( lp_csString->GetAt( lp_csString->GetLength() - 1 ) != TCHAR( 92 ))
    {
      *lp_csString += TCHAR( 92 );
    }
  }
}

void CEHelper::RemoveSlash( CString* lp_csString )
{
  if ( lp_csString->GetLength() > 1 )
  {
    if ( lp_csString->GetAt( lp_csString->GetLength() - 1 ) == TCHAR( 92 ))
    {
      lp_csString->Delete(( lp_csString->GetLength() - 1 ));
    }
  }
}

void CEHelper::RemoveForwardSlash( CString* lp_csString )
{
  if ( lp_csString->GetLength() > 1 )
  {
    if ( lp_csString->GetAt( 0 ) == TCHAR( 92 ))
    {
      lp_csString->Delete( 0 );
    }
  }
}

void CEHelper::MakeBytesSizeString( CString* lp_csString, DWORD64 l_dword64 )
{
  lp_csString->Empty();
  long double l_doubleValue = long double( __int64( l_dword64 ));
  float l_floatValue;
  CString l_csValue, l_csType = _T( " b" );
  if ( l_doubleValue > 999999999999 )
  {
    l_doubleValue /= 1099511627776;
    l_csType = _T( " Tb" );
  }
  if ( l_doubleValue > 999999999 )
  {
    l_doubleValue /= 1073741824;
    l_csType = _T( " Gb" );
  }
  if ( l_doubleValue > 999999 )
  {
    l_doubleValue /= 1048576;
    l_csType = _T( " Mb" );
  }
  if ( l_doubleValue > 999 )
  {
    l_doubleValue /= 1024;
    l_csType = _T( " Kb" );
  }
  l_floatValue = float( l_doubleValue );
  l_csValue.Format( _T( "%f" ), l_floatValue );
  if ( l_csValue.GetLength() > 5 )
  {
    l_csValue = l_csValue.Left( 5 );
  }
  l_csValue += l_csType;
  *lp_csString = l_csValue;
}

void CEHelper::MakeTimeSizeString( CString* lp_csString, DWORD l_dwordTime )
{
  lp_csString->Empty();

  DWORD l_dwordSec = l_dwordTime / 1000;

  DWORD l_dwordVal;
  CString l_csValue, l_csTmp;

  if ( l_dwordSec > 3600 )
  {
    l_dwordVal = l_dwordSec / 3600;
    l_dwordSec = l_dwordSec - ( l_dwordVal * 3600 );
    l_csValue.Format( _T( "%d:" ), l_dwordVal );
    *lp_csString += l_csValue;
  }

  if (( l_dwordSec > 60 ) || ( l_csValue.IsEmpty() == FALSE ))
  {
    l_dwordVal = l_dwordSec / 60;
    l_dwordSec = l_dwordSec - ( l_dwordVal * 60 );
    l_csValue.Format( _T( "%d:" ), l_dwordVal );
    *lp_csString += l_csValue;
  }

  //	if (( l_dwordTime > 60 ) || ( l_csValue.IsEmpty() == FALSE ))
  //	{
  //		l_dwordVal = l_dwordSec / 60;
  //		l_dwordSec = l_dwordSec - ( l_dwordVal * 60 );
  l_csValue.Format( _T( "%d" ), l_dwordSec );
  *lp_csString += l_csValue;

  //		if ( l_dwordSec == 0 )
  //		{
  float l_fl = float( l_dwordTime - (( l_dwordTime / 1000 ) * 1000 ));
  l_csValue.Format( _T( ".%f" ), l_fl );

  if ( l_csValue.GetLength() > 3 )
  {
    l_csTmp = l_csValue.Left( 3 );
    l_csValue = l_csTmp;
    *lp_csString += l_csValue;
  }
  //		}
  //	}

  //			l_csValue.Format( "  %d sec", l_dwordSeconds );
  //			*lp_csString += l_csValue;
}


DWORD64 CEHelper::MakeDword64( DWORD l_dwordLow, DWORD l_dwordHigh )
{
  DWORD64 l_dword64 = l_dwordHigh;
  l_dword64 = l_dword64 << 32;
  l_dword64 |= l_dwordLow;
  return l_dword64;
}

BOOL CEHelper::GetHexFromText( LPCSTR lp_strStr, DWORD l_dwordBytes, DWORD& l_dwordOutput )
{
  BYTE l_tcharChar;
  l_dwordOutput = 0;
  DWORD l_dwordMult = 0x10;
  l_dwordMult <<= (( l_dwordBytes - 1 ) * 8 );
  do
  {
    l_tcharChar = *lp_strStr;
    if (( l_tcharChar < 48 ) || ( l_tcharChar > 102 ) || (( l_tcharChar > 57 ) && ( l_tcharChar < 65 )) || (( l_tcharChar > 70 ) && ( l_tcharChar < 97 )))
    {
      return FALSE;
    }
    l_tcharChar -= 48;
    if ( l_tcharChar > 9 )
    {
      l_tcharChar &= ( ~32 );
      l_tcharChar -= 7;
    }
    l_dwordOutput = l_dwordOutput + ( l_tcharChar * l_dwordMult );
    l_dwordMult >>= 4;
    lp_strStr++;
  } while ( l_dwordMult > 0 );
  return TRUE;
}

BOOL CEHelper::GetHexFromText( LPCWSTR lp_strStr, DWORD l_dwordBytes, DWORD& l_dwordOutput )
{
  TCHAR l_tcharChar;
  l_dwordOutput = 0;
  DWORD l_dwordMult = 0x10;
  l_dwordMult <<= (( l_dwordBytes - 1 ) * 8 );
  do
  {
    l_tcharChar = *lp_strStr;
    if (( l_tcharChar < 48 ) || ( l_tcharChar > 102 ) || (( l_tcharChar > 57 ) && ( l_tcharChar < 65 )) || (( l_tcharChar > 70 ) && ( l_tcharChar < 97 )))
    {
      return FALSE;
    }
    l_tcharChar -= 48;
    if ( l_tcharChar > 9 )
    {
      l_tcharChar &= ( ~32 );
      l_tcharChar -= 7;
    }
    l_dwordOutput = l_dwordOutput + ( l_tcharChar * l_dwordMult );
    l_dwordMult >>= 4;
    lp_strStr++;
  } while ( l_dwordMult > 0 );
  return TRUE;
}

BOOL CEHelper::GetTextFromHex( CString* lp_csStr, DWORD l_dwordBytes, DWORD l_dwordInput )
{
  BYTE l_tcharChar;
  DWORD l_dwordValue, l_dwordMask = 0xF0;
  lp_csStr->Empty();
  l_dwordBytes <<= 1;
  l_dwordMask <<= (( l_dwordBytes - 2 ) * 4 );
  for ( ; l_dwordBytes > 0; l_dwordBytes-- )
  {
    l_dwordValue = l_dwordInput & l_dwordMask;
    l_dwordValue >>= (( l_dwordBytes - 1 ) * 4 );
    l_tcharChar = LOBYTE( l_dwordValue );
    l_tcharChar += 48;
    if ( l_tcharChar > 57 )
    {
      l_tcharChar += 7;
    }
    *lp_csStr += TCHAR( l_tcharChar );
    l_dwordMask >>= 0x04;
  }
  return TRUE;
}

void CEHelper::PN( DWORD l_dwordNumber )
{
  CString l_csString;
  l_csString.Format( _T( "%d" ), l_dwordNumber );
  AfxMessageBox( l_csString );
}

void CEHelper::PrintArray( CStringArray* lp_csString )
{
  CString l_csString;
  for ( int l_intCnt = 0; l_intCnt < lp_csString->GetSize(); l_intCnt++ )
  {
    l_csString += lp_csString->GetAt( l_intCnt );
    l_csString += _T( "\r\n" );
  }
  AfxMessageBox( l_csString );
}


/*
BOOL CEHelper::SearchStringInArray( CStringArray* lp_cStringsArray , CString l_csString , CString* lp_csOutput )
{
  BOOL l_boolResult = FALSE;
  CString l_csTemp;
  DWORD l_dwordSizeSrc = l_csString.GetLength();
  for ( DWORD l_dwordCnt = 0 ; l_dwordCnt < DWORD( lp_cStringsArray->GetSize()) ; l_dwordCnt++ )
  {
    l_csTemp = lp_cStringsArray->GetAt( l_dwordCnt );
    if ( DWORD( l_csTemp.GetLength()) >= l_dwordSizeSrc )
    {
      *lp_csOutput = LPCSTR( l_csTemp );
      l_csTemp = l_csTemp.Mid( 0 , l_dwordSizeSrc );
      if ( l_csTemp.CompareNoCase( l_csString ) == 0 )
      {
        *lp_csOutput = lp_csOutput->Mid( l_dwordSizeSrc , ( lp_csOutput->GetLength() - l_dwordSizeSrc ));
        if ( lp_csOutput->GetLength() > 0 )
        {
          l_boolResult = TRUE;
          break;
        }
      }
    }
  }
  return l_boolResult;
}

BOOL CEHelper::GetStringHex( CString* lp_csString  , DWORD  l_dwordNum , BYTE l_byteSigns ) // 8 by default
{
  BOOL l_boolResult = FALSE;
  BYTE l_byteTemp;
  lp_csString->Empty();
  for ( BYTE l_byteMakeSigns = 0; l_byteMakeSigns < l_byteSigns; l_byteMakeSigns++ )
  {

    l_byteTemp = BYTE( l_dwordNum & 0x0F );
    l_byteTemp += 48;
    if ( l_byteTemp > 57 )
    {
      l_byteTemp+= 7;
    }
    lp_csString->Insert( 0 , TCHAR( l_byteTemp ));
    l_dwordNum = l_dwordNum >> 0x04;
  }
  return l_boolResult;
}


BOOL CEHelper::CreateFoldersFromArray( CStringArray* lp_csaFolders )
{
  BOOL l_boolResult = TRUE;
  CString l_csFolder;
  for ( int l_intCnt = 0 ; l_intCnt < lp_csaFolders->GetSize(); l_intCnt++ )
  {
    if ( CreateDirectory( lp_csaFolders->GetAt( l_intCnt ) , NULL ) == 0 )
    {
      if ( GetLastError() != ERROR_ALREADY_EXISTS )
      {
        l_boolResult = FALSE;
      }
    }
  }
  return l_boolResult;
}
*/

/*BOOL CEHelper::IsValidObject( LPVOID lp_voidObject )
{
  BOOL l_boolResult = FALSE;
  try
  {
    const type_info& l_typeInfo = typeid( lp_voidObject );
    l_boolResult = TRUE;
  }
  catch( ... )
  {
  }
  return l_boolResult;
}*/

BOOL CEHelper::CompareStringsByMask( CString* lp_csString, LPCTSTR lp_strMask, BOOL l_boolNoCase )
{
  BOOL l_boolResult = FALSE;
  TCHAR l_tcharCharSrc, l_tcharMask;

  DWORD l_dwordLengthSrc = lp_csString->GetLength();
  DWORD l_dwordLengthMask = DWORD( _tcslen( lp_strMask ));
  if ( l_dwordLengthSrc >= l_dwordLengthMask )
  {
    l_dwordLengthSrc = l_dwordLengthMask;
  }
  else
  {
    return l_boolResult;
  }
  for ( DWORD l_dwordIter = 0; l_dwordIter < l_dwordLengthSrc; l_dwordIter++ )
  {
    l_boolResult = FALSE;
    l_tcharCharSrc = lp_csString->GetAt( l_dwordIter );
    if ( lp_strMask[ l_dwordIter ] == 42 )
    {
      l_boolResult = TRUE;
      continue;
    }
    if ( lp_strMask[ l_dwordIter ] == 35 )
    {
      if ( l_tcharCharSrc < 48 || l_tcharCharSrc > 57 )
      {
        break;
      }
      else
      {
        l_boolResult = TRUE;
        continue;
      }
    }
    if ( l_boolNoCase )
    {
      l_tcharMask = BYTE( lp_strMask[ l_dwordIter ] & 32 );
      l_tcharCharSrc |= l_tcharMask;
    }
    if ( l_tcharCharSrc != lp_strMask[ l_dwordIter ] )
    {
      break;
    }

    l_boolResult = TRUE;
  }
  return l_boolResult;
}

void CEHelper::DeleteForceSpaces( CString* lp_csString )
{
  while ( lp_csString->GetLength() > 0 )
  {
    if ( lp_csString->GetAt( 0 ) == 32 )
    {
      lp_csString->Delete( 0 );
    }
    else
    {
      break;
    }
  };
}

void CEHelper::DeleteBackwardSpaces( CString* lp_csString )
{
  int l_intCnt = lp_csString->GetLength();
  while ( l_intCnt > 0 )
  {
    if ( lp_csString->GetAt( l_intCnt ) == 32 )
    {
      lp_csString->Delete( l_intCnt );
      l_intCnt--;
    }
    else
    {
      break;
    }
  };
}


BOOL CEHelper::GetProfileBinary( LPCTSTR lp_strSection, LPCTSTR lp_strValue, LPBYTE lp_byteData, UINT l_uintBytes )
{
  BOOL l_boolResult = FALSE;
  UINT	l_uintAllocatedSize;
  LPBYTE	lp_byteAllocatedBuffer;
  if ( AfxGetApp()->GetProfileBinary( lp_strSection, lp_strValue, &lp_byteAllocatedBuffer, &l_uintAllocatedSize ) == TRUE )
  {
    if ( l_uintAllocatedSize > 0 )
    {
      if ( l_uintAllocatedSize > l_uintBytes )
      {
        l_uintAllocatedSize = l_uintBytes;
      }
      memcpy( LPVOID( lp_byteData ), lp_byteAllocatedBuffer, l_uintAllocatedSize );
      delete[] lp_byteAllocatedBuffer;
      l_boolResult = TRUE;
    }
  }
  return l_boolResult;
}


/*
BOOL CEHelper::CompareNonEqualStrigns( CString* lp_csSource , CString* lp_csTemplate )
{
  BOOL l_boolResult = FALSE;
  CString l_csName;
  int l_intTemplate = lp_csTemplate->GetLength();
  int l_intSource = lp_csSource->GetLength();
  if ( l_intSource >= l_intTemplate && l_intTemplate > 0 )
  {
    l_csName = lp_csSource->Mid( 0 , l_intTemplate );
    if ( l_csName.CompareNoCase( *lp_csTemplate ) == 0 )
    {
      l_boolResult = TRUE;
    }
  }
  return l_boolResult;
}

BOOL CEHelper::GetCurrentTimeString( CString* lp_csTime )
{
  SYSTEMTIME l_stSysTime;
  GetSystemTime( &l_stSysTime );
  CString l_csDate, l_csTime;
  GetDateString( &l_stSysTime , &l_csDate );
  GetTimeString( &l_stSysTime , &l_csTime );
  lp_csTime->Format( "%s %s",  l_csDate , l_csTime );
  return TRUE;
}

BOOL CEHelper::GetDateString( SYSTEMTIME* lp_stSys , CString* lp_csDate )
{ //"dd MMMM yyyy"
  GetDateFormat( LOCALE_SYSTEM_DEFAULT , LOCALE_NOUSEROVERRIDE  | DATE_LONGDATE , lp_stSys , 0, lp_csDate->GetBufferSetLength( 256 ) , 256 );
  lp_csDate->ReleaseBuffer();
  return TRUE;
}

BOOL CEHelper::GetTimeString( SYSTEMTIME* lp_stSys , CString* lp_csTime )
{ // "HH':'mm':'ss tt"
  GetTimeFormat( LOCALE_SYSTEM_DEFAULT , LOCALE_NOUSEROVERRIDE  , lp_stSys , 0 , lp_csTime->GetBufferSetLength( 256 ) , 256 );
  lp_csTime->ReleaseBuffer();
  return TRUE;
}
*/