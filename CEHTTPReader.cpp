#include "stdafx.h"

#include "CEHTTPReader.h"

#include <algorithm>
#include <memory>

namespace {
using InternetHandle = std::unique_ptr<void, decltype(&InternetCloseHandle)>;
}

CEHTTPReader::CEHTTPReader() {
  SetUserAgent(BACKUPTIME);
}

CEHTTPReader::~CEHTTPReader() {
}

DWORD CEHTTPReader::GetInternetFileIntoMemory(LPCWSTR url) {
  if (GetBufferSize() == 0) {
    return 0;
  }
  std::fill(buffer_.begin(), buffer_.end(), BYTE(0));
  InternetHandle session(InternetOpen(GetUserAgent(), INTERNET_OPEN_TYPE_PRECONFIG, nullptr, nullptr, 0), InternetCloseHandle);
  if (!session) {
    return 0;
  }
  InternetHandle connection(InternetOpenUrl(session.get(), url, nullptr, 0, INTERNET_FLAG_DONT_CACHE, 0), InternetCloseHandle);
  DWORD bytes_read = 0;
  if (!connection || !InternetReadFile(connection.get(), GetBuffer(), GetBufferSize(), &bytes_read)) {
    return 0;
  }
  return bytes_read;
}

DWORD CEHTTPReader::SaveInternetFileToDisk(LPCWSTR url, LPCWSTR path) {
  InternetHandle session(InternetOpen(GetUserAgent(), INTERNET_OPEN_TYPE_PRECONFIG, nullptr, nullptr, 0), InternetCloseHandle);
  if (!session) {
    return 0;
  }
  InternetHandle connection(InternetOpenUrl(session.get(), url, nullptr, 0, INTERNET_FLAG_DONT_CACHE, 0), InternetCloseHandle);
  if (!connection) {
    return 0;
  }
  CEFile file;
  if (!file.Open(path, CEFile::eModeReadWrite | CEFile::eModeCreate | CEFile::eModeNoTruncate) || !file.SetLength(0)) {
    return 0;
  }
  std::vector<BYTE> buffer(8192);
  DWORD total = 0;
  for (;;) {
    DWORD bytes_read = 0;
    if (!InternetReadFile(connection.get(), buffer.data(), static_cast<DWORD>(buffer.size()), &bytes_read)) {
      return 0;
    }
    if (bytes_read == 0) {
      return total;
    }
    DWORD written = 0;
    if (total > MAXDWORD - bytes_read || !file.Write(buffer.data(), bytes_read, &written) || written != bytes_read) {
      return 0;
    }
    total += bytes_read;
  }
}
