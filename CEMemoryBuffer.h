// Document modified at : Saturday, April 03, 2010 8:29:52 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CEMemoryBuffer.h: interface for the CEMemoryBuffer class.
#pragma once

class CEMemoryBuffer
{
public:
  CEMemoryBuffer();
  ~CEMemoryBuffer();

  LPBYTE AllocateBuffer( const SIZE_T l_dwordBufferSize );
  BOOL FreeBuffer();

  LPBYTE GetBuffer()
  {
    return mp_byteBuffer;
  };

  SIZE_T GetBufferSize()
  {
    return m_dwordBufferSize;
  };

  DWORD64 CalculateMemorySize( const DWORD64 l_dword64SizeOfFiles, const BYTE l_bytePercentage );

  BOOL TestMemory();
  void FillMemoryWith( BYTE l_byteToFill );

private:

  void ResetValues();

  BOOL CheckMemoryWith( BYTE l_byteToFill );

  SIZE_T m_dwordBufferSize; // SIZE_T can be used
  LPBYTE mp_byteBuffer;

};

typedef CEMemoryBuffer* LPMEMORYBUFFER;
