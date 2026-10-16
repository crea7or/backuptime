// Document modified at : Tuesday, October 18, 2005 10:00:51 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CERichEditMemoryStorage.h: interface for the CERichEditMemoryStorage class.
#pragma once

#include <vector>

class CERichEditMemoryStorage : public EDITSTREAM {
 public:

  enum StreamWay {
    enModeStreamIn = 0,
    enModeStreamOut = 1,
  };

  CERichEditMemoryStorage(LPBYTE buffer, DWORD buffer_size, DWORD mode = enModeStreamIn);
  virtual ~CERichEditMemoryStorage();

  static DWORD CALLBACK OutCallback(DWORD_PTR cookie, LPBYTE buffer, LONG byte_count, LONG* bytes_written);
  static DWORD CALLBACK InCallback(DWORD_PTR cookie, LPBYTE buffer, LONG byte_count, LONG* bytes_written);

  void ClearValues();
  void ClearBuffer();
  void AllocateBuffer(DWORD message_text_size);
  void AddBuffer(LPBYTE buffer_to_add, DWORD add_buffer_size);

  void SetBuffer(LPBYTE buffer) {
    owned_buffer_.clear();
    buffer_ = buffer;
  }

  LPBYTE GetBuffer() {
    return owned_buffer_.empty() ? buffer_ : owned_buffer_.data();
  }

  void SetBufferSize(DWORD buffer_size) {
    buffer_size_ = buffer_size;
  }

  DWORD GetBufferSize() {
    return buffer_size_;
  }

  void SetCopiedSize(DWORD copied) {
    copied_ = copied;
  }

  DWORD GetCopiedSize() {
    return copied_;
  }

 protected:

  DWORD copied_;
  DWORD buffer_size_;
  LPBYTE buffer_;
  std::vector<BYTE> owned_buffer_;
};

using CERichEditMemoryStoragePointer = CERichEditMemoryStorage*;
