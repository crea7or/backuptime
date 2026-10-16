// Document modified at : Thursday, November 10, 2005 07:35:42 AM , by user : Pavel Sokolov , from computer : CREA7OR
// CERichEditMemoryStorage.cpp: implementation of the CERichEditMemoryStorage class.
#include "stdafx.h"

#include "CERichEditMemoryStorage.h"

#include <algorithm>
#include <stdexcept>

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

CERichEditMemoryStorage::CERichEditMemoryStorage(LPBYTE buffer, DWORD buffer_size, DWORD mode) {
  //	SetMessage( NULL );
  SetBuffer(buffer);
  SetBufferSize(buffer_size);
  SetCopiedSize(0);

  dwError = 0;
  dwCookie = reinterpret_cast<DWORD_PTR>(this);

  if (mode == enModeStreamIn) {
    pfnCallback = CERichEditMemoryStorage::InCallback;
  } else {
    pfnCallback = CERichEditMemoryStorage::OutCallback;
  }
}

CERichEditMemoryStorage::~CERichEditMemoryStorage() {
}

void CERichEditMemoryStorage::ClearValues() {
  ClearBuffer();
  SetCopiedSize(0);
}

void CERichEditMemoryStorage::ClearBuffer() {
  owned_buffer_.clear();
  buffer_ = nullptr;
  SetBufferSize(0);
  SetCopiedSize(0);
}

void CERichEditMemoryStorage::AllocateBuffer(DWORD size) {
  owned_buffer_.assign(size, BYTE(0));
  buffer_ = nullptr;
  SetBufferSize(size);
  SetCopiedSize(0);
}

void CERichEditMemoryStorage::AddBuffer(LPBYTE buffer, DWORD size) {
  if (GetBufferSize() > MAXDWORD - size) {
    throw std::length_error("RichEdit stream exceeds the supported size");
  }
  if (size == 0) {
    return;
  }
  if (buffer_ != nullptr && owned_buffer_.empty()) {
    owned_buffer_.assign(buffer_, buffer_ + GetBufferSize());
    buffer_ = nullptr;
  }
  owned_buffer_.insert(owned_buffer_.end(), buffer, buffer + size);
  SetBufferSize(static_cast<DWORD>(owned_buffer_.size()));
}

DWORD CALLBACK CERichEditMemoryStorage::OutCallback(DWORD_PTR cookie, LPBYTE buffer, LONG bytes, LONG* written) {
  if (written == nullptr || bytes < 0 || (bytes > 0 && buffer == nullptr) || cookie == 0) {
    return ERROR_INVALID_PARAMETER;
  }
  *written = 0;
  auto* storage = reinterpret_cast<CERichEditMemoryStorage*>(cookie);
  try {
    storage->AddBuffer(buffer, static_cast<DWORD>(bytes));
  } catch (const std::bad_alloc&) {
    return ERROR_NOT_ENOUGH_MEMORY;
  } catch (const std::length_error&) {
    return ERROR_BUFFER_OVERFLOW;
  }
  *written = bytes;
  return 0;
}

DWORD CALLBACK CERichEditMemoryStorage::InCallback(DWORD_PTR cookie, LPBYTE buffer, LONG bytes, LONG* written) {
  if (written == nullptr || bytes < 0 || (bytes > 0 && buffer == nullptr) || cookie == 0) {
    return ERROR_INVALID_PARAMETER;
  }
  *written = 0;
  auto* storage = reinterpret_cast<CERichEditMemoryStorage*>(cookie);
  if (storage->GetCopiedSize() > storage->GetBufferSize()) {
    return ERROR_INVALID_DATA;
  }
  DWORD copied = std::min(storage->GetBufferSize() - storage->GetCopiedSize(), static_cast<DWORD>(bytes));
  if (copied > 0) {
    if (storage->GetBuffer() == nullptr) {
      return ERROR_INVALID_DATA;
    }
    memcpy(buffer, storage->GetBuffer() + storage->GetCopiedSize(), copied);
  }
  *written = static_cast<LONG>(copied);
  storage->SetCopiedSize(storage->GetCopiedSize() + copied);
  return 0;
}