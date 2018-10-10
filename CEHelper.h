// Document modified at : Wednesday, May 12, 2010 11:59:02 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CEHelper.h: interface for the CEHelper class.
#pragma once

class CEHelper
{
public:
  CEHelper();
  ~CEHelper();

  /*	static BOOL GetFileName( CString* lp_csFile , CString* lp_csName, CString* lp_csPath = NULL );*/
  /*	static BOOL SearchStringInArray( CStringArray* lp_cStringsArray , CString l_csString , CString* lp_csOutput );*/
  static void ArrayToCombo( CComboBox* lp_ctrlComboBox, CStringArray* lp_csaArray, CPtrArray* lp_ptrArray = NULL, LPCTSTR lp_strSelect = NULL );
  //	void ArrayStrToCombo( CComboBox* lp_ctrlComboBox , CStringArray* lp_csaPaths , LPCTSTR lp_strSelect );
  //	void ArrayPtrToCombo( CComboBox* lp_ctrlComboBox , CPrtArray* lp_ptrArray );
  static void CompleteSlash( CString* lp_csString );
  static void RemoveSlash( CString* lp_csString );
  static void RemoveForwardSlash( CString* lp_csString );
  static int CountTheSymbols( LPCTSTR lp_strString, TCHAR l_charSymbol );

  static void PlayBeep();

  static void GetTDFormat( CTime* lp_mfcTime, CString* lp_csResult, BOOL l_boolNoSec = FALSE );
  static void GetTimeAndDateFormat( SYSTEMTIME* lp_stSystemTime, LPCTSTR lp_strFormatTime, LPCTSTR lp_strFormatDate, CString* lp_csResult, BOOL l_boolNoSec );
  static void GetTimeDateFormat( SYSTEMTIME* lp_stSystemTime, LPCTSTR lp_strFormatTime, LPCTSTR lp_strFormatDate, CString* lp_csResult, LCTYPE l_ctypeTimeDate, BOOL l_boolNoSec );
  static void MakeTimeSizeString( CString* lp_csString, DWORD l_dwordTime );


  static BOOL GetProfileBinary( LPCTSTR lp_strSection, LPCTSTR lp_strValue, LPBYTE lp_byteData, UINT l_uintBytes );
  static DWORD RecommendMemoryBufferSize();
  static LPBYTE AllocateBuffer( DWORD64 l_dword64ItemSize, LPDWORD lp_dwordBufferSize );
  static void FreeBuffer( LPBYTE lp_byteBuffer );

  /*	static BOOL DeleteForceSpaces( CString* lp_csString );
    static BOOL DeleteBackwardSpaces(  CString* lp_csString );
    static BOOL CompareNonEqualStrigns( CString* lp_csSource , CString* lp_csTemplate );
    static BOOL GetStringHex( CString* lp_csString  , DWORD  l_dwordNum , BYTE l_byteSigns );// 8 by default
    static BOOL GetCurrentTimeString( CString* lp_csTime );
    static BOOL GetDateString( SYSTEMTIME* lp_stSys , CString* lp_csDate );
    static BOOL GetTimeString( SYSTEMTIME* lp_stSys , CString* lp_csTime );*/
    /*	static BOOL CreateFoldersFromArray( CStringArray* lp_csaFolders );*/

  static void MakeBytesSizeString( CString* lp_csString, DWORD64 l_dword64 );
  static DWORD64 MakeDword64( DWORD l_dwordLow, DWORD l_dwordHigh );

  static void DeleteForceSpaces( CString* lp_csString );
  static void DeleteBackwardSpaces( CString* lp_csString );
  static BOOL CompareStringsByMask( CString* lp_csString, LPCTSTR lp_strMask, BOOL l_boolNoCase = TRUE );
  static BOOL GetHexFromText( LPCSTR lp_strStr, DWORD l_dwordBytes, DWORD& l_dwordOutput );
  static BOOL GetHexFromText( LPCWSTR lp_strStr, DWORD l_dwordBytes, DWORD& l_dwordOutput );
  static BOOL GetTextFromHex( CString* lp_csStr, DWORD l_dwordBytes, DWORD l_dwordInput );

  static void WriteStringToRegistry( HKEY l_hRootKey, LPCTSTR lp_strSubKey, LPCTSTR lp_strValueName, LPCTSTR lp_strValue );
  static void DeleteStringFromRegistry( HKEY l_hRootKey, LPCTSTR lp_strSubKey, LPCTSTR lp_strValueName );


  #ifdef _UNICODE
  static CString CEHelper::ASCIItoUNICODE( LPCSTR lp_strASCII );
  static LPSTR CEHelper::UNICODEtoASCII( CString* l_csUnicode, UINT l_uCodePage = CP_ACP ); // free string after use!
  #endif


  // Debug
  static void PN( DWORD );
  static void PrintArray( CStringArray* lp_csString );

};
