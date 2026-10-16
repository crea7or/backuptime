// Document modified at : Tuesday, February 06, 2007 07:14:01 AM , by user : Pavel Sokolov , from computer : CREA7OR
// CEHTTPReader.h: interface for the CEHTTPReader class.
#pragma once

#include <functional>
#include <vector>

class CEHTTPReader {
 public:

  CEHTTPReader();
  virtual ~CEHTTPReader();

  DWORD GetInternetFileIntoMemory(LPCWSTR url);
  DWORD SaveInternetFileToDisk(LPCWSTR url, LPCWSTR path);

  using ChunkReader = std::function<BOOL(LPBYTE, DWORD, LPDWORD)>;
  DWORD ReadResponse(const ChunkReader& reader);
  DWORD SaveResponseToDisk(const ChunkReader& reader, LPCWSTR path);

  bool LastReadSucceeded() const {
    return read_succeeded_;
  }

  void SetCancellation(const std::function<bool()>& cancelled) {
    cancelled_ = cancelled;
  }

  void SetUserAgent(LPCWSTR agent) {
    user_agent_ = agent;
  }

  LPCWSTR GetUserAgent() {
    return user_agent_;
  }

  void FreeBuffer() {
    buffer_.clear();
  }

  void AllocateBuffer(DWORD size) {
    buffer_.assign(static_cast<size_t>(size) + 1, BYTE(0));
  }

  LPBYTE GetBuffer() {
    return GetBufferSize() == 0 ? nullptr : buffer_.data();
  }

  DWORD GetBufferSize() {
    return buffer_.empty() ? 0 : static_cast<DWORD>(buffer_.size() - 1);
  }

 protected:

  std::vector<BYTE> buffer_;
  CString user_agent_;
  bool read_succeeded_ = false;
  std::function<bool()> cancelled_;

  bool IsCancelled() const {
    return cancelled_ && cancelled_();
  }
};

using CEHTTPReaderPointer = CEHTTPReader*;
