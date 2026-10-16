// Document modified at : Tuesday, February 06, 2007 07:14:01 AM , by user : Pavel Sokolov , from computer : CREA7OR
// CEHTTPReader.h: interface for the CEHTTPReader class.
#pragma once

#include <functional>
#include <vector>

class CEHTTPReader {
 public:

  CEHTTPReader();
  virtual ~CEHTTPReader();

  DWORD GetInternetFileIntoMemory(LPCWSTR lp_strUrl);
  DWORD SaveInternetFileToDisk(LPCWSTR lp_strUrl, LPCWSTR lp_strPath);

  using ChunkReader = std::function<BOOL(LPBYTE, DWORD, LPDWORD)>;
  DWORD ReadResponse(const ChunkReader& reader);
  DWORD SaveResponseToDisk(const ChunkReader& reader, LPCWSTR path);

  bool LastReadSucceeded() const {
    return read_succeeded_;
  }

  void SetCancellation(const std::function<bool()>& cancelled) {
    cancelled_ = cancelled;
  }

  void SetUserAgent(LPCWSTR lp_strAgent) {
    m_csUserAgent = lp_strAgent;
  }

  LPCWSTR GetUserAgent() {
    return m_csUserAgent;
  }

  void FreeBuffer() {
    buffer_.clear();
  }

  void AllocateBuffer(DWORD l_dwordSize) {
    buffer_.assign(static_cast<size_t>(l_dwordSize) + 1, BYTE(0));
  }

  LPBYTE GetBuffer() {
    return GetBufferSize() == 0 ? nullptr : buffer_.data();
  }

  DWORD GetBufferSize() {
    return buffer_.empty() ? 0 : static_cast<DWORD>(buffer_.size() - 1);
  }

 protected:

  std::vector<BYTE> buffer_;
  CString m_csUserAgent;
  bool read_succeeded_ = false;
  std::function<bool()> cancelled_;

  bool IsCancelled() const {
    return cancelled_ && cancelled_();
  }
};

typedef CEHTTPReader* LPHTTPREADER;
