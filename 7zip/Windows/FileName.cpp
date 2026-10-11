// Document modified at : Friday, March 19, 2010 2:20:44 AM , by user : Pavel Sokolov , from computer : CREA7OR
// Windows/FileName.cpp

#include "stdafx.h"

#include "FileName.h"

#include "../Common/Wildcard.h"

namespace NWindows {
namespace NFile {
namespace NName {

void NormalizeDirPathPrefix(CSysString& dirPath) {
  if (dirPath.IsEmpty())
    return;
  if (dirPath.ReverseFind(kDirDelimiter) != dirPath.Length() - 1)
    dirPath += kDirDelimiter;
}

#ifndef _UNICODE
void NormalizeDirPathPrefix(UString& dirPath) {
  if (dirPath.IsEmpty())
    return;
  if (dirPath.ReverseFind(wchar_t(kDirDelimiter)) != dirPath.Length() - 1)
    dirPath += wchar_t(kDirDelimiter);
}
#endif

const wchar_t kExtensionDelimiter = L'.';

void SplitNameToPureNameAndExtension(const UString& fullName, UString& pureName, UString& extensionDelimiter, UString& extension) {
  int index = fullName.ReverseFind(kExtensionDelimiter);
  if (index < 0) {
    pureName = fullName;
    extensionDelimiter.Empty();
    extension.Empty();
  } else {
    pureName = fullName.Left(index);
    extensionDelimiter = kExtensionDelimiter;
    extension = fullName.Mid(index + 1);
  }
}

}  // namespace NName
}  // namespace NFile
}  // namespace NWindows
