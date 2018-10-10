// Document modified at : Tuesday, October 18, 2005 10:00:51 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CERichEditMemoryStorage.h: interface for the CERichEditMemoryStorage class.
#pragma once

class CERichEditMemoryStorage : public EDITSTREAM
{
public:

  enum StreamWay
  {
    enModeStreamIn = 0,
    enModeStreamOut = 1,
  };

  //	CERichEditMemoryStorage( CEMessage* lp_ceMessage, DWORD l_dwordMode = enModeStreamIn );
  CERichEditMemoryStorage( LPBYTE lp_byteBuffer, DWORD l_dwordBufferSize, DWORD l_dwordMode = enModeStreamIn );
  virtual ~CERichEditMemoryStorage();

  static DWORD CALLBACK OutCallback( DWORD l_dwordCookie, LPBYTE lp_byteBuffer, LONG l_longBytes, LONG * lp_longWritten );
  static DWORD CALLBACK InCallback( DWORD l_dwordCookie, LPBYTE lp_byteBuffer, LONG l_longBytes, LONG * lp_longWritten );

  void ClearValues();
  void ClearBuffer();
  void AllocateBuffer( DWORD l_dwordMessageTextSize );
  void AddBuffer( LPBYTE lp_byteBufferToAdd, DWORD l_dwordAddBufferSize );

  void SetBuffer( LPBYTE lp_byteBuffer )
  {
    mp_byteBuffer = lp_byteBuffer;
  };
  LPBYTE GetBuffer()
  {
    return mp_byteBuffer;
  };

  void SetBufferSize( DWORD l_dwordBufferSize )
  {
    m_dwordBufferSize = l_dwordBufferSize;
  };
  DWORD GetBufferSize()
  {
    return m_dwordBufferSize;
  };

  void SetCopiedSize( DWORD l_dwordCopied )
  {
    m_dwordCopied = l_dwordCopied;
  };
  DWORD GetCopiedSize()
  {
    return m_dwordCopied;
  };
  /*
    void SetMessage( LPMESSAGE lp_ceMessage )
    {
      mp_ceMessage = lp_ceMessage;
    }
    LPMESSAGE GetMessage()
    {
      return mp_ceMessage;
    }
  */
protected:

  //	LPMESSAGE mp_ceMessage;
  DWORD m_dwordCopied;
  DWORD m_dwordBufferSize;
  LPBYTE mp_byteBuffer;

};

typedef CERichEditMemoryStorage* LPRICHEDITMEMORYSTORAGE;
