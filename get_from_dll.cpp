// Document modified at : Sunday, January 24, 2010 4:10:59 AM , by user : Pavel Sokolov , from computer : CREA7OR
// get_from_dll.cpp: implementation of the CEGetFromDll class.
#include "stdafx.h"
#include "get_from_dll.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

CEGetFromDll::CEGetFromDll( LPCWSTR lp_strName )
{
  OpenDll( lp_strName );
}

CEGetFromDll::~CEGetFromDll()
{
  CloseDll();
}

void CEGetFromDll::OpenDll( LPCWSTR lp_strName )
{
  m_hInst = ::LoadLibrary( lp_strName );
}

void CEGetFromDll::CloseDll()
{
  ::FreeLibrary( m_hInst );
}

FARPROC CEGetFromDll::GetProcAddress( LPCSTR lp_strName )
{
  return ::GetProcAddress( m_hInst, lp_strName );
}
