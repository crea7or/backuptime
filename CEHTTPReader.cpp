#include "stdafx.h"

#include "CEHTTPReader.h"

#include <algorithm>
#include <memory>

namespace {
using InternetHandle = std::unique_ptr<void, decltype(&InternetCloseHandle)>;

bool SetTimeouts(HINTERNET session) {
  DWORD timeout = 5000;
  return InternetSetOption(session, INTERNET_OPTION_CONNECT_TIMEOUT, &timeout, sizeof(timeout)) &&
         InternetSetOption(session, INTERNET_OPTION_SEND_TIMEOUT, &timeout, sizeof(timeout)) &&
         InternetSetOption(session, INTERNET_OPTION_RECEIVE_TIMEOUT, &timeout, sizeof(timeout));
}
}  // namespace

CEHTTPReader::CEHTTPReader() {
  SetUserAgent(BACKUPTIME);
}

CEHTTPReader::~CEHTTPReader() {
}

DWORD CEHTTPReader::GetInternetFileIntoMemory(LPCWSTR url) {
  read_succeeded_ = false;
  std::fill(buffer_.begin(), buffer_.end(), BYTE(0));
  if (GetBufferSize() == 0 || IsCancelled()) {
    return 0;
  }
  InternetHandle session(InternetOpen(GetUserAgent(), INTERNET_OPEN_TYPE_PRECONFIG, nullptr, nullptr, 0), InternetCloseHandle);
  if (!session || !SetTimeouts(session.get()) || IsCancelled()) {
    return 0;
  }
  InternetHandle connection(InternetOpenUrl(session.get(), url, nullptr, 0, INTERNET_FLAG_DONT_CACHE, 0), InternetCloseHandle);
  if (!connection) {
    return 0;
  }
  return ReadResponse([&](LPBYTE buffer, DWORD size, LPDWORD read) {
    return InternetReadFile(connection.get(), buffer, size, read);
  });
}

DWORD CEHTTPReader::ReadResponse(const ChunkReader& reader) {
  read_succeeded_ = false;
  std::fill(buffer_.begin(), buffer_.end(), BYTE(0));
  if (GetBufferSize() == 0 || !reader) {
    SetLastError(ERROR_INSUFFICIENT_BUFFER);
    return 0;
  }
  DWORD total = 0;
  for (;;) {
    BYTE probe = 0;
    const DWORD available = GetBufferSize() - total;
    const DWORD requested = available ? available : 1;
    DWORD read = 0;
    if (IsCancelled() || !reader(available ? GetBuffer() + total : &probe, requested, &read) || read > requested ||
        (!available && read != 0)) {
      std::fill(buffer_.begin(), buffer_.end(), BYTE(0));
      return 0;
    }
    if (read == 0) {
      read_succeeded_ = true;
      return total;
    }
    total += read;
  }
}

DWORD CEHTTPReader::SaveInternetFileToDisk(LPCWSTR url, LPCWSTR path) {
  InternetHandle session(InternetOpen(GetUserAgent(), INTERNET_OPEN_TYPE_PRECONFIG, nullptr, nullptr, 0), InternetCloseHandle);
  if (!session || !SetTimeouts(session.get()) || IsCancelled()) {
    return 0;
  }
  InternetHandle connection(InternetOpenUrl(session.get(), url, nullptr, 0, INTERNET_FLAG_DONT_CACHE, 0), InternetCloseHandle);
  if (!connection) {
    return 0;
  }
  return SaveResponseToDisk(
      [&](LPBYTE buffer, DWORD size, LPDWORD read) {
        return InternetReadFile(connection.get(), buffer, size, read);
      },
      path);
}

DWORD CEHTTPReader::SaveResponseToDisk(const ChunkReader& reader, LPCWSTR path) {
  if (!reader || IsCancelled())
    return 0;
  // Raw file I/O keeps this worker path independent of Core and UI error dialogs.
  const HANDLE file = CreateFile(path, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
  if (file == INVALID_HANDLE_VALUE) {
    return 0;
  }
  std::unique_ptr<void, decltype(&CloseHandle)> file_owner(file, CloseHandle);
  std::vector<BYTE> buffer(8192);
  DWORD total = 0;
  for (;;) {
    DWORD bytes_read = 0;
    if (IsCancelled() || !reader(buffer.data(), static_cast<DWORD>(buffer.size()), &bytes_read) || bytes_read > buffer.size()) {
      return 0;
    }
    if (bytes_read == 0) {
      return FlushFileBuffers(file) ? total : 0;
    }
    DWORD written = 0;
    if (total > MAXDWORD - bytes_read || !WriteFile(file, buffer.data(), bytes_read, &written, nullptr) || written != bytes_read) {
      return 0;
    }
    total += bytes_read;
  }
}
