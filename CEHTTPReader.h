// Document modified at : Tuesday, February 06, 2007 07:14:01 AM , by user : Pavel Sokolov , from computer : CREA7OR
// CEHTTPReader.h: interface for the CEHTTPReader class.
#pragma once

#include "CEMemoryBuffer.h"

class CEHTTPReader
{
public:
  CEHTTPReader();
  virtual ~CEHTTPReader();

  DWORD GetInternetFileIntoMemory( LPCWSTR lp_strUrl );
  DWORD SaveInternetFileToDisk( LPCWSTR lp_strUrl, LPCWSTR lp_strPath );

  void SetUserAgent( LPCWSTR lp_strAgent )
  {
    m_csUserAgent = lp_strAgent;
  }

  LPCWSTR GetUserAgent()
  {
    return m_csUserAgent;
  }

  void FreeBuffer()
  {
    m_ceBuffer.FreeBuffer();
  }

  void AllocateBuffer( DWORD l_dwordSize )
  {
    m_ceBuffer.AllocateBuffer( l_dwordSize );
  }

  LPBYTE GetBuffer()
  {
    return m_ceBuffer.GetBuffer();
  }

  DWORD GetBufferSize()
  {
    return m_ceBuffer.GetBufferSize();
  }

protected:

  CEMemoryBuffer m_ceBuffer;
  CString m_csUserAgent;

};

typedef CEHTTPReader* LPHTTPREADER;
