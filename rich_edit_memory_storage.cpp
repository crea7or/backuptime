// Document modified at : Thursday, November 10, 2005 07:35:42 AM , by user : Pavel Sokolov , from computer : CREA7OR
// rich_edit_memory_storage.cpp: implementation of the CERichEditMemoryStorage class.
#include "stdafx.h"
#include "rich_edit_memory_storage.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

CERichEditMemoryStorage::CERichEditMemoryStorage( LPBYTE lp_byteBuffer, DWORD l_dwordBufferSize, DWORD l_dwordMode )
{
  //	SetMessage( NULL );
  SetBuffer( lp_byteBuffer );
  SetBufferSize( l_dwordBufferSize );
  SetCopiedSize( 0 );

  dwError = 0;
  dwCookie = DWORD_PTR( this );  // a DWORD would truncate the pointer on x64

  if ( l_dwordMode == enModeStreamIn )
  {
    pfnCallback = CERichEditMemoryStorage::InCallback;
  }
  else
  {
    pfnCallback = CERichEditMemoryStorage::OutCallback;
  }
}

CERichEditMemoryStorage::~CERichEditMemoryStorage()
{}

void CERichEditMemoryStorage::ClearValues()
{
  SetBuffer( NULL );
  SetBufferSize( 0 );
  SetCopiedSize( 0 );
}

void CERichEditMemoryStorage::ClearBuffer()
{
  if ( GetBuffer() != NULL )
  {
    free( GetBuffer());
    SetBuffer( NULL );
  }
  SetBufferSize( 0 );
}

void CERichEditMemoryStorage::AllocateBuffer( DWORD l_dwordMessageTextSize )
{
  ClearBuffer();
  SetBuffer( LPBYTE( malloc( l_dwordMessageTextSize )));
  SetBufferSize( l_dwordMessageTextSize );
  memset( GetBuffer(), 0, GetBufferSize());
}

void CERichEditMemoryStorage::AddBuffer( LPBYTE lp_byteBufferToAdd, DWORD l_dwordAddBufferSize )
{
  LPBYTE lp_bytePtr;
  DWORD l_dwordOldBufferSize;
  if ( GetBuffer() != NULL )
  {
    l_dwordOldBufferSize = GetBufferSize();
    SetBuffer( LPBYTE( realloc( GetBuffer(), l_dwordAddBufferSize + GetBufferSize())));
    SetBufferSize( GetBufferSize() + l_dwordAddBufferSize );

    lp_bytePtr = GetBuffer() + l_dwordOldBufferSize;
    memcpy( lp_bytePtr, lp_byteBufferToAdd, l_dwordAddBufferSize );
  }
  else
  {
    AllocateBuffer( l_dwordAddBufferSize );
    memcpy( GetBuffer(), lp_byteBufferToAdd, l_dwordAddBufferSize );
  }
}

DWORD CERichEditMemoryStorage::OutCallback( DWORD_PTR l_dwordCookie, LPBYTE lp_byteBuffer, LONG l_longBytes, LONG * lp_longWritten )
{
  CERichEditMemoryStorage* lp_ceMemoryStorage = reinterpret_cast< CERichEditMemoryStorage* >( l_dwordCookie );
  lp_ceMemoryStorage->AddBuffer( lp_byteBuffer, l_longBytes );
  *lp_longWritten = l_longBytes;
  return 0;
}

DWORD CERichEditMemoryStorage::InCallback( DWORD_PTR l_dwordCookie, LPBYTE lp_byteBuffer, LONG l_longBytes, LONG * lp_longWritten )
{
  CERichEditMemoryStorage* lp_ceMemoryStorage = reinterpret_cast< CERichEditMemoryStorage* >( l_dwordCookie );
  DWORD l_dwordCopied = lp_ceMemoryStorage->GetBufferSize() - lp_ceMemoryStorage->GetCopiedSize();
  LPBYTE lp_byteFrom = lp_ceMemoryStorage->GetBuffer() + lp_ceMemoryStorage->GetCopiedSize();
  if ( l_dwordCopied > DWORD( l_longBytes ))
  {
    l_dwordCopied = l_longBytes;
  }

  if ( l_dwordCopied )
  {
    memcpy( lp_byteBuffer, lp_byteFrom, l_dwordCopied );
  }

  *lp_longWritten = l_dwordCopied;

  l_dwordCopied += lp_ceMemoryStorage->GetCopiedSize();
  lp_ceMemoryStorage->SetCopiedSize( l_dwordCopied );

  return 0;
}
