// Document modified at : Tuesday, May 03, 2011 1:01:57 AM , by user : Pavel Sokolov , from computer : CREA7OR
// CEMemoryBuffer.cpp: implementation of the CEMemoryBuffer class.
#include "stdafx.h"
#include "CEMemoryBuffer.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

CEMemoryBuffer::CEMemoryBuffer()
{
  ResetValues();
}

CEMemoryBuffer::~CEMemoryBuffer()
{
  FreeBuffer();
}

void CEMemoryBuffer::ResetValues()
{
  m_dwordBufferSize = 0;
  mp_byteBuffer = NULL;
}

BOOL CEMemoryBuffer::FreeBuffer()
{
  BOOL l_boolResult = TRUE;
  if ( mp_byteBuffer != NULL )
  {
    free( mp_byteBuffer );
  }
  ResetValues();
  return l_boolResult;
}

LPBYTE CEMemoryBuffer::AllocateBuffer( const SIZE_T l_dwordBufferSize )
{
  FreeBuffer();

  mp_byteBuffer = LPBYTE( malloc( l_dwordBufferSize ));
  if ( mp_byteBuffer != NULL )
  {
    m_dwordBufferSize = l_dwordBufferSize;
  }

  return mp_byteBuffer;
}

BOOL CEMemoryBuffer::TestMemory()
{
  BOOL l_boolResult = FALSE;
  do
  {
    FillMemoryWith( 0xFF );
    if ( CheckMemoryWith( 0xFF ) == FALSE )
    {
      break;
    }
    FillMemoryWith( 0xAA );
    if ( CheckMemoryWith( 0xAA ) == FALSE )
    {
      break;
    }
    FillMemoryWith( 0x55 );
    if ( CheckMemoryWith( 0x55 ) == FALSE )
    {
      break;
    }
    FillMemoryWith( 0x00 );
    if ( CheckMemoryWith( 0x00 ) == FALSE )
    {
      break;
    }
    l_boolResult = TRUE;
  } while ( FALSE );

  return l_boolResult;
}

void CEMemoryBuffer::FillMemoryWith( BYTE l_byteToFill )
{
  if ( m_dwordBufferSize > 0 )
  {
    memset( mp_byteBuffer, l_byteToFill, m_dwordBufferSize );
  }
}

BOOL CEMemoryBuffer::CheckMemoryWith( BYTE l_byteToFill )
{
  BOOL l_boolResult = TRUE;
  for ( DWORD l_dwordInd = 0; l_dwordInd < m_dwordBufferSize; l_dwordInd++ )
  {
    if ( mp_byteBuffer[ l_dwordInd ] != l_byteToFill )
    {
      l_boolResult = FALSE;
      break;
    }
  }
  return l_boolResult;
}

DWORD64 CEMemoryBuffer::CalculateMemorySize( const DWORD64 l_dword64SizeOfFiles, const BYTE l_bytePercentage )
{
  DWORD64 l_dword64Result = 0;

  MEMORYSTATUSEX l_stBuffer;
  memset( &l_stBuffer, 0, sizeof( MEMORYSTATUSEX ));
  l_stBuffer.dwLength = sizeof( MEMORYSTATUSEX );
  DWORD64 l_dword64MemoryRecom;

  if ( GlobalMemoryStatusEx( &l_stBuffer ))
  {
    l_dword64MemoryRecom = (( l_stBuffer.ullAvailPhys / 100 ) * l_bytePercentage );
    if ( l_dword64SizeOfFiles <= l_dword64MemoryRecom ) // a lot memory
    {
      l_dword64Result = l_dword64SizeOfFiles;
    }
    else
    {
      l_dword64Result = l_dword64MemoryRecom;
    }
  }
  else
  {
    CEError l_ceError;
  }

  return l_dword64Result;
}

