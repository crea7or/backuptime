// Document modified at : Wednesday, October 10, 2018 1:06:17 AM , by user : Pavel , from computer : CREA7OR
// Document modified at : Monday, April 26, 2010 2:19:21 AM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#define INVALID_SET_FILE_POINTER ((DWORD)-1)

class CEFile
{
public:
/*	enum CopyFlags
	{
		enNone =          0x0000,
		enOverwriteIfOld =          0x0001,
		enOverwriteIfNew =         0x0002,
		enOverwrite =         0x0003,
		enOverwriteReadOnly =         0x0004
	};*/
	enum OpenFlags
	{
	eModeRead =          0x0000,
	eModeWrite =         0x0001,
	eModeReadWrite =     0x0002,
	eShareCompat =       0x0000,
	eShareExclusive =    0x0010,
	eShareDenyWrite =    0x0020,
	eShareDenyRead =     0x0030,
	eShareDenyNone =     0x0040,
	eModeNoInherit =     0x0080,
	eModeCreate =        0x1000,
	eModeNoTruncate =    0x2000
	};
	enum SeekPosition
	{
		eFileBegin = 0x0,
		eFileCurrent = 0x1,
		eFileEnd = 0x2
	};

// Constructors
	CEFile();
	~CEFile();
	CEFile( HANDLE l_hFile );
	CEFile( LPCTSTR lp_szFileName, DWORD l_dwordOpenFlags, HANDLE l_hTemplate = NULL  );

// Attributes
	operator HFILE()
	{
		return UINT( m_hFile );
	}

	HANDLE GetHandle()
	{
		return m_hFile;
	}
	//BOOL GetPosition( DWORD& l_dwordNewPosition );
	DWORD64 GetPosition();
	BOOL SetPosition( LONGLONG l_longlongNewPos, DWORD l_dwordMethod = FILE_CURRENT, LARGE_INTEGER*  lp_stPosResult = NULL );


	BOOL Open(LPCTSTR lp_strFileName, DWORD l_dwordOpenFlags, HANDLE l_hTemplate = NULL  );
	BOOL SeekToEnd( LPDWORD lp_dwordSeek = NULL )
	{
		return Seek( 0 , eFileEnd , lp_dwordSeek );
	}
	BOOL SeekToBegin()
	{
		return Seek( 0 , eFileBegin );
	}
	CEFile* Duplicate();
	BOOL Seek(LONG l_longOffset, DWORD l_dwordFrom , LPDWORD lp_dwordNew = NULL );
	BOOL SetLength( DWORD l_dwordNewLen );
	DWORD64 GetLength();
	BOOL GetStatus( WIN32_FIND_DATA* lp_stStatus);
	BOOL Read( void* lp_voidBufer, DWORD l_dwordCount , LPDWORD lp_dwordRead );
	BOOL Write(const LPVOID lp_voidBuffer, DWORD l_dwordCount, LPDWORD lp_dwordWritten );
	BOOL LockRange( DWORD dwPos, DWORD dwCount );
	BOOL UnlockRange( DWORD dwPos, DWORD dwCount );
	BOOL Flush();
	BOOL Close();
	BOOL IsValid();
	LPCTSTR GetFileName()
	{
		return m_csFileName;
	};

	BOOL SetFileAttributes( DWORD l_dwordAttr );
	DWORD GetFileAttributes();

	BOOL GetFileTime( LPFILETIME lpCreationTime, LPFILETIME lpLastAccessTime, LPFILETIME lpLastWriteTime );
	BOOL SetFileTime( LPFILETIME lpCreationTime, LPFILETIME lpLastAccessTime, LPFILETIME lpLastWriteTime );

// Static Operatiors
//	static BOOL CopyFile( LPCTSTR lp_strFromName, LPCTSTR lp_strToName, LPBYTE lp_byteBuffer, DWORD l_dwordBufferSize );
	static BOOL CopyFileAttributes( LPCTSTR lp_strFileFrom, LPCTSTR lp_strFileTo );
	static BOOL CopyFileAttributes( CEFile* lp_strFileFrom, CEFile* lp_strFileTo );
	static BOOL CopyFolderAttributes( LPCTSTR lp_strFileFrom, LPCTSTR lp_strFileTo );

	static BOOL ShellCopy( LPCTSTR lp_strFileFrom, LPCTSTR lp_strFileTo );
	static BOOL ApiCopy( LPCTSTR lp_strFileFrom, LPCTSTR lp_strFileTo );
	static BOOL IsSameFileTime( FILETIME* lp_strFileFirst, FILETIME* lp_strFileSecond, DWORD l_dwordResolution = 1 );
	static BOOL IsAccessible( LPCTSTR lp_strFilename );
	static BOOL SetFileAttributes( LPCTSTR lp_strName, DWORD l_dwordAttr );
	static DWORD GetFileAttributes( LPCTSTR lp_strName );

	static BOOL Rename( LPCTSTR lpszOldName,	LPCTSTR lpszNewName );
	static BOOL GetCurrentFolder( CString* lp_csStrign );
	static CString GetCurrentFolder();
	static int GetFilesByMask( CStringArray* lp_csaNames , LPCTSTR lp_strPath , BOOL l_boolFolders = FALSE );
	static BOOL Remove( LPCTSTR lp_strFileName );
	static BOOL RemoveFolder( LPCTSTR lpszFolderName );
	static BOOL GetStatus( LPCTSTR lp_strFileName , WIN32_FIND_DATA* lp_stStatus );
	static BOOL GetLength( LPCTSTR lp_strFileName , LPDWORD lp_dwordSize );
	static BOOL GetLength( LPCTSTR lp_strFileName , DWORD64* lp_dword64Size );
	static BOOL IsExist( LPCTSTR lp_strName );
	static BOOL DeleteExist( LPCTSTR lp_strName );
	static BOOL IsDriveName( LPCTSTR lp_strName );
	static BOOL CreateFolder( LPCTSTR lp_strName );
	static BOOL PickTheFolder( CWnd* lp_mfcWnd, CString *lp_csFolder );
	static BOOL PickTheFile( CWnd* lp_mfcWnd, CString *lp_csFolder, LPCTSTR lp_strMask );
	static void ReplaceBadSymbols( LPSTRING lp_csString );
	static BOOL IsDots( LPCTSTR lp_strName );

	struct OPENFILENAMEEX : public OPENFILENAME
	{
		void*	pvReserved;
		DWORD	dwReserved;
		DWORD	FlagsEx;
	};

protected:

	HANDLE m_hFile;
	CString m_csFileName;
	BOOL m_boolCloseOnDelete;
};

typedef CEFile* LPFILE;