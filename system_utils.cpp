#include "stdafx.h"
#include "system_utils.h"
#include <shellapi.h>

namespace SystemUtils
{
  // used to add filename to the path with checking the trailing slash
  std::wstring PathAppendFileName( const wchar_t* path, const wchar_t* fileName )
  {
    std::wstring result( path );
    if ( result.size() > 0 )
    {
      if ( result[ result.size() - 1 ] != L'\\' && result[ result.size() - 1 ] != L'/' )
      {
        result += L'\\';
      }
      result += fileName;
    }
    return result;
  }

  // used to extract filename from the path
  std::wstring GetFileNameFromPath( const wchar_t* fileFullPath )
  {
    wchar_t fileFullName[ _MAX_PATH ];
    wchar_t fileName[ _MAX_FNAME ];
    wchar_t fileExtension[ _MAX_EXT ];
    _wsplitpath_s( fileFullPath, NULL, 0, NULL, 0, fileName, _MAX_FNAME, fileExtension, _MAX_EXT );
    _wmakepath_s( fileFullName, _MAX_PATH, NULL, NULL, fileName, fileExtension );
    return std::wstring( fileFullName );
  }

  std::wstring GetModuleFolder()
  {
    wchar_t filePath[ _MAX_PATH ];
    GetModuleFileName( NULL, filePath, _MAX_PATH );
    return std::wstring( GetFolderFromPath( filePath ));
  }

  std::wstring GetFolderFromPath( const wchar_t* fileName )
  {
    wchar_t filePath[ _MAX_PATH ];
    wchar_t driveName[ _MAX_DRIVE ], path[ _MAX_PATH ];
    _wsplitpath_s( fileName, driveName, _MAX_DRIVE, path, _MAX_PATH, NULL, 0, NULL, 0 );
    _wmakepath_s( filePath, _MAX_PATH, driveName, path, NULL, NULL );
    return std::wstring( filePath );
  }
}