// Document modified at : Friday, May 14, 2010 11:26:24 AM , by user : Pavel Sokolov , from computer : CREA7OR
// seven_zip_archive.cpp: implementation of the CE7Zip class.
#include "stdafx.h"

// Instantiate SDK GUIDs before any COM interface headers declare them.
// clang-format off
#include "sdk/CPP/Common/MyInitGuid.h"
// clang-format on

#include "seven_zip_archive.h"
#include "com_support.h"
#include "sdk/CPP/7zip/Archive/IArchive.h"
#include "sdk/CPP/7zip/IPassword.h"

// use another CLSIDs, if you want to support other formats (zip, rar, ...).
// {23170F69-40C1-278A-1000-000110070000}
DEFINE_GUID( CLSID_CFormat7z, 0x23170F69, 0x40C1, 0x278A, 0x10, 0x00, 0x00, 0x01, 0x10, 0x07, 0x00, 0x00 );

#define kDllName L"7z.dll"

typedef UINT32( WINAPI * CreateObjectFunc )( const GUID *clsID, const GUID *interfaceID, void **outObject );

namespace
{
HRESULT LastErrorResult()
{
  DWORD error = ::GetLastError();
  return error != 0 ? HRESULT_FROM_WIN32( error ) : E_FAIL;
}

HRESULT SeekFile( HANDLE file, Int64 offset, UInt32 seekOrigin, UInt64 *newPosition )
{
  if ( seekOrigin > FILE_END )
  {
    return STG_E_INVALIDFUNCTION;
  }
  LARGE_INTEGER distance, result;
  distance.QuadPart = offset;
  if ( !::SetFilePointerEx( file, distance, &result, seekOrigin ))
  {
    return LastErrorResult();
  }
  if ( newPosition != NULL )
  {
    *newPosition = UInt64( result.QuadPart );
  }
  return S_OK;
}

// 7z.dll is loaded from the application folder only, never from the DLL search path
HMODULE Load7ZipLibrary()
{
  std::vector<wchar_t> path( 32768 );
  DWORD length = ::GetModuleFileNameW( NULL, &path[ 0 ], DWORD( path.size()));
  if ( length == 0 || length >= path.size())
  {
    return NULL;
  }
  std::wstring folder( &path[ 0 ], length );
  size_t separator = folder.find_last_of( L"\\/" );
  if ( separator == std::wstring::npos )
  {
    return NULL;
  }
  folder.resize( separator + 1 );
  return ::LoadLibraryExW(( folder + kDllName ).c_str(), NULL, LOAD_WITH_ALTERED_SEARCH_PATH );
}
}

class CInFileStream :
  public IInStream,
  public IStreamGetSize,
  public CMyUnknownImp
{
public:
  Z7_COM_UNKNOWN_IMP_3( IInStream, ISequentialInStream, IStreamGetSize )

public:
  CInFileStream() : m_hFile( INVALID_HANDLE_VALUE )
  {}

  virtual ~CInFileStream()
  {
    if ( m_hFile != INVALID_HANDLE_VALUE )
    {
      ::CloseHandle( m_hFile );
    }
  }

  bool Open( LPCWSTR path )
  {
    m_hFile = ::CreateFileW( path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, NULL );
    return m_hFile != INVALID_HANDLE_VALUE;
  }

  STDMETHOD( Read )( void *data, UInt32 size, UInt32 *processedSize )
  {
    DWORD read = 0;
    BOOL result = ::ReadFile( m_hFile, data, size, &read, NULL );
    if ( processedSize != NULL )
    {
      *processedSize = read;
    }
    return result ? S_OK : LastErrorResult();
  }

  STDMETHOD( Seek )( Int64 offset, UInt32 seekOrigin, UInt64 *newPosition )
  {
    return SeekFile( m_hFile, offset, seekOrigin, newPosition );
  }

  STDMETHOD( GetSize )( UInt64 *size )
  {
    LARGE_INTEGER fileSize;
    if ( !::GetFileSizeEx( m_hFile, &fileSize ))
    {
      return LastErrorResult();
    }
    *size = UInt64( fileSize.QuadPart );
    return S_OK;
  }

private:
  HANDLE m_hFile;
};

class COutFileStream :
  public IOutStream,
  public CMyUnknownImp
{
public:
  Z7_COM_UNKNOWN_IMP_2( IOutStream, ISequentialOutStream )

public:
  COutFileStream() : m_hFile( INVALID_HANDLE_VALUE )
  {}

  virtual ~COutFileStream()
  {
    Close();
  }

  bool Create( LPCWSTR path )
  {
    m_hFile = ::CreateFileW( path, GENERIC_WRITE, FILE_SHARE_READ, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL );
    return m_hFile != INVALID_HANDLE_VALUE;
  }

  // reports a failed close, data may not be written to disk before it
  bool Close()
  {
    bool result = true;
    if ( m_hFile != INVALID_HANDLE_VALUE )
    {
      result = ::CloseHandle( m_hFile ) != FALSE;
      m_hFile = INVALID_HANDLE_VALUE;
    }
    return result;
  }

  STDMETHOD( Write )( const void *data, UInt32 size, UInt32 *processedSize )
  {
    DWORD written = 0;
    BOOL result = ::WriteFile( m_hFile, data, size, &written, NULL );
    if ( processedSize != NULL )
    {
      *processedSize = written;
    }
    return result ? S_OK : LastErrorResult();
  }

  STDMETHOD( Seek )( Int64 offset, UInt32 seekOrigin, UInt64 *newPosition )
  {
    return SeekFile( m_hFile, offset, seekOrigin, newPosition );
  }

  STDMETHOD( SetSize )( UInt64 newSize )
  {
    UInt64 currentPosition;
    RINOK( SeekFile( m_hFile, 0, FILE_CURRENT, &currentPosition ));
    RINOK( SeekFile( m_hFile, Int64( newSize ), FILE_BEGIN, NULL ));
    BOOL resized = ::SetEndOfFile( m_hFile );
    RINOK( SeekFile( m_hFile, Int64( currentPosition ), FILE_BEGIN, NULL ));
    return resized ? S_OK : LastErrorResult();
  }

private:
  HANDLE m_hFile;
};

CE7Zip::CE7Zip()
{}

CE7Zip::~CE7Zip()
{}

class CArchiveUpdateCallback :
  public IArchiveUpdateCallback2,
  public ICryptoGetTextPassword2,
  public CMyUnknownImp
{
public:
  Z7_COM_UNKNOWN_IMP_4( IArchiveUpdateCallback2, IArchiveUpdateCallback, IProgress, ICryptoGetTextPassword2 )

public:
  // IProgress
  STDMETHOD( SetTotal )( UInt64 size );
  STDMETHOD( SetCompleted )( const UInt64 *completeValue );

  // IUpdateCallback2
  STDMETHOD( GetUpdateItemInfo )( UInt32 index, Int32 *newData, Int32 *newProperties, UInt32 *indexInArchive );
  STDMETHOD( GetProperty )( UInt32 index, PROPID propID, PROPVARIANT *value );
  STDMETHOD( GetStream )( UInt32 index, ISequentialInStream **inStream );
  STDMETHOD( SetOperationResult )( Int32 operationResult );
  STDMETHOD( GetVolumeSize )( UInt32 index, UInt64 *size );
  STDMETHOD( GetVolumeStream )( UInt32 index, ISequentialOutStream **volumeStream );
  STDMETHOD( CryptoGetTextPassword2 )( Int32 *passwordIsDefined, BSTR *password );

public:

  std::vector<UInt64> VolumesSizes;
  std::wstring VolName;
  std::wstring VolExt;

  std::wstring DirPrefix;
  const std::vector<CDirItem> *DirItems;

  bool PasswordIsDefined;
  std::wstring Password;
  bool AskPassword;

  bool m_NeedBeClosed;

  std::vector<std::wstring> FailedFiles;
  std::vector<HRESULT> FailedCodes;

  CArchiveUpdateCallback() : DirItems( 0 ), PasswordIsDefined( false ), AskPassword( false ), m_NeedBeClosed( false )
  {};

  virtual ~CArchiveUpdateCallback()
  {
    Finilize();
  }
  HRESULT Finilize();

  void Init( const std::vector<CDirItem> *dirItems )
  {
    DirItems = dirItems;
    m_NeedBeClosed = false;
    FailedFiles.clear();
    FailedCodes.clear();
  }
};

STDMETHODIMP CArchiveUpdateCallback::SetTotal( UInt64 /* size */ )
{
  return S_OK;
}

STDMETHODIMP CArchiveUpdateCallback::SetCompleted( const UInt64 * /* completeValue */ )
{
  return S_OK;
}

STDMETHODIMP CArchiveUpdateCallback::GetUpdateItemInfo( UInt32 /* index */, Int32 *newData, Int32 *newProperties, UInt32 *indexInArchive )
{
  if ( newData != NULL )
    *newData = 1;
  if ( newProperties != NULL )
    *newProperties = 1;
  if ( indexInArchive != NULL )
    *indexInArchive = ( UInt32 )-1;
  return S_OK;
}

STDMETHODIMP CArchiveUpdateCallback::GetProperty( UInt32 index, PROPID propID, PROPVARIANT *value )
{
  if ( value == NULL )
  {
    return E_POINTER;
  }
  ::PropVariantInit( value );

  if ( propID == kpidIsAnti )
  {
    value->vt = VT_BOOL;
    value->boolVal = VARIANT_FALSE;
    return S_OK;
  }

  if ( index >= DirItems->size())
  {
    return E_INVALIDARG;
  }
  const CDirItem &dirItem = ( *DirItems )[ index ];
  switch ( propID )
  {
    case kpidPath:
      value->vt = VT_BSTR;
      value->bstrVal = ::SysAllocString( dirItem.Name.c_str());
      if ( value->bstrVal == NULL )
      {
        value->vt = VT_EMPTY;
        return E_OUTOFMEMORY;
      }
      break;
    case kpidIsDir:
      value->vt = VT_BOOL;
      value->boolVal = dirItem.isDir() ? VARIANT_TRUE : VARIANT_FALSE;
      break;
    case kpidSize:
      value->vt = VT_UI8;
      value->uhVal.QuadPart = dirItem.Size;
      break;
    case kpidAttrib:
      value->vt = VT_UI4;
      value->ulVal = dirItem.Attrib;
      break;
    case kpidCTime:
      value->vt = VT_FILETIME;
      value->filetime = dirItem.CTime;
      break;
    case kpidATime:
      value->vt = VT_FILETIME;
      value->filetime = dirItem.ATime;
      break;
    case kpidMTime:
      value->vt = VT_FILETIME;
      value->filetime = dirItem.MTime;
      break;
  }
  return S_OK;
}

HRESULT CArchiveUpdateCallback::Finilize()
{
  if ( m_NeedBeClosed )
  {
    m_NeedBeClosed = false;
  }
  return S_OK;
}

STDMETHODIMP CArchiveUpdateCallback::GetStream( UInt32 index, ISequentialInStream **inStream )
{
  RINOK( Finilize());

  if ( inStream == NULL )
  {
    return E_POINTER;
  }
  *inStream = NULL;
  if ( index >= DirItems->size())
  {
    return E_INVALIDARG;
  }
  const CDirItem &dirItem = ( *DirItems )[ index ];

  if ( dirItem.isDir())
    return S_OK;

  {
    CInFileStream *inStreamSpec = new CInFileStream;
    CMyComPtr<ISequentialInStream> inStreamLoc( inStreamSpec );
    std::wstring path = DirPrefix + dirItem.FullPath;
    if ( !inStreamSpec->Open( path.c_str()))
    {
      DWORD sysError = ::GetLastError();
      FailedCodes.push_back( HRESULT_FROM_WIN32( sysError ));
      FailedFiles.push_back( path );
      return S_FALSE;
    }
    *inStream = inStreamLoc.Detach();
  }
  return S_OK;
}

STDMETHODIMP CArchiveUpdateCallback::SetOperationResult( Int32 /* operationResult */ )
{
  m_NeedBeClosed = true;
  return S_OK;
}

STDMETHODIMP CArchiveUpdateCallback::GetVolumeSize( UInt32 index, UInt64 *size )
{
  if ( VolumesSizes.empty())
    return S_FALSE;
  if ( index >= ( UInt32 )VolumesSizes.size())
    index = UInt32( VolumesSizes.size() - 1 );
  *size = VolumesSizes[ index ];
  return S_OK;
}

STDMETHODIMP CArchiveUpdateCallback::GetVolumeStream( UInt32 index, ISequentialOutStream **volumeStream )
{
  wchar_t number[ 16 ];
  swprintf_s( number, L"%02u", index + 1 );
  std::wstring fileName = VolName;
  fileName += L'.';
  fileName += number;
  fileName += VolExt;
  COutFileStream *streamSpec = new COutFileStream;
  CMyComPtr<ISequentialOutStream> streamLoc( streamSpec );
  if ( !streamSpec->Create( fileName.c_str()))
    return LastErrorResult();
  *volumeStream = streamLoc.Detach();
  return S_OK;
}

STDMETHODIMP CArchiveUpdateCallback::CryptoGetTextPassword2( Int32 *passwordIsDefined, BSTR *password )
{
  if ( !PasswordIsDefined )
  {
    if ( AskPassword )
    {
      // You can ask real password here from user
      // Password = GetPassword(OutStream);
      // PasswordIsDefined = true;
      return E_ABORT;
    }
  }
  *passwordIsDefined = PasswordIsDefined ? 1 : 0;
  *password = ::SysAllocString( Password.c_str());
  return *password != NULL ? S_OK : E_OUTOFMEMORY;
}

BOOL CE7Zip::AddFileToArchive( LPCWSTR lp_wstrFileName, LPCWSTR lp_wstrFullPath )
{
  WIN32_FILE_ATTRIBUTE_DATA data;
  if ( lp_wstrFileName == NULL || lp_wstrFullPath == NULL || !::GetFileAttributesExW( lp_wstrFullPath, GetFileExInfoStandard, &data ))
  {
    return FALSE;
  }

  CDirItem di;
  di.Attrib = data.dwFileAttributes;
  di.Size = ( UInt64( data.nFileSizeHigh ) << 32 ) | data.nFileSizeLow;
  di.CTime = data.ftCreationTime;
  di.ATime = data.ftLastAccessTime;
  di.MTime = data.ftLastWriteTime;
  di.Name = lp_wstrFileName;
  di.FullPath = lp_wstrFullPath;
  dirItems.push_back( di );
  return TRUE;
}

BOOL CE7Zip::CloseArhive( LPCWSTR lp_wstrArchiveName )
{
  HMODULE library = Load7ZipLibrary();
  if ( library == NULL )
  {
    return FALSE;
  }

  BOOL result = FALSE;
  CreateObjectFunc createObjectFunc = ( CreateObjectFunc )::GetProcAddress( library, "CreateObject" );
  if ( createObjectFunc != NULL )
  {
    // every COM object of 7z.dll is released inside this block, before the library is freed
    CMyComPtr<IOutArchive> outArchive;
    if ( createObjectFunc( &CLSID_CFormat7z, &IID_IOutArchive, ( void ** )&outArchive ) == S_OK )
    {
      COutFileStream *outFileStreamSpec = new COutFileStream;
      CMyComPtr<IOutStream> outFileStream = outFileStreamSpec;
      if ( outFileStreamSpec->Create( lp_wstrArchiveName ))
      {
        CArchiveUpdateCallback *updateCallbackSpec = new CArchiveUpdateCallback;
        CMyComPtr<IArchiveUpdateCallback2> updateCallback( updateCallbackSpec );
        updateCallbackSpec->Init( &dirItems );

        HRESULT updateResult = outArchive->UpdateItems( outFileStream, UInt32( dirItems.size()), updateCallback );
        updateCallbackSpec->Finilize();
        bool closed = outFileStreamSpec->Close();
        result = updateResult == S_OK && closed && updateCallbackSpec->FailedFiles.empty();
      }
    }
  }
  ::FreeLibrary( library );
  return result;
}
