#pragma once

#include <string>
#include <windows.h>

namespace SystemUtils
{
  // used to add filename to the path with checking the trailing slash
  std::wstring PathAppendFileName( const wchar_t* path, const wchar_t* fileName );

  // used to extract filename from the path
  std::wstring GetFileNameFromPath( const wchar_t* fileFullPath );

  // current module folder without trailing slash
  std::wstring GetModuleFolder();

  // get folder from path to file
  std::wstring GetFolderFromPath( const wchar_t* fileName );

  template< typename T, size_t size >
  size_t array_length( T( &)[ size ])
  {
    return size;
  }
}

