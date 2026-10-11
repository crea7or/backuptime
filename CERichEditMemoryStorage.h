// Document modified at : Tuesday, October 18, 2005 10:00:51 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CERichEditMemoryStorage.h: interface for the CERichEditMemoryStorage class.
#pragma once

#include <vector>

class CERichEditMemoryStorage : public EDITSTREAM
{
public:

  enum StreamWay
  {
    enModeStreamIn = 0,
    enModeStreamOut = 1,
  };

  CERichEditMemoryStorage( LPBYTE lp_byteBuffer, DWORD l_dwordBufferSize, DWORD l_dwordMode = enModeStreamIn );
  virtual ~CERichEditMemoryStorage();

  static DWORD CALLBACK OutCallback( DWORD_PTR l_dwordCookie, LPBYTE lp_byteBuffer, LONG l_longBytes, LONG * lp_longWritten );
  static DWORD CALLBACK InCallback( DWORD_PTR l_dwordCookie, LPBYTE lp_byteBuffer, LONG l_longBytes, LONG * lp_longWritten );

  void ClearValues();
  void ClearBuffer();
  void AllocateBuffer( DWORD l_dwordMessageTextSize );
  void AddBuffer( LPBYTE lp_byteBufferToAdd, DWORD l_dwordAddBufferSize );

  void SetBuffer( LPBYTE lp_byteBuffer )
  {
    owned_buffer_.clear();
    mp_byteBuffer = lp_byteBuffer;
  }

  LPBYTE GetBuffer()
  {
    return owned_buffer_.empty() ? mp_byteBuffer : owned_buffer_.data();
  }

  void SetBufferSize( DWORD l_dwordBufferSize )
  {
    m_dwordBufferSize = l_dwordBufferSize;
  }

  DWORD GetBufferSize()
  {
    return m_dwordBufferSize;
  }

  void SetCopiedSize( DWORD l_dwordCopied )
  {
    m_dwordCopied = l_dwordCopied;
  }

  DWORD GetCopiedSize()
  {
    return m_dwordCopied;
  }

protected:

  DWORD m_dwordCopied;
  DWORD m_dwordBufferSize;
  LPBYTE mp_byteBuffer;
  std::vector<BYTE> owned_buffer_;
};

typedef CERichEditMemoryStorage* LPRICHEDITMEMORYSTORAGE;
