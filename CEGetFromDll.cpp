// Document modified at : Sunday, January 24, 2010 4:10:59 AM , by user : Pavel Sokolov , from computer : CREA7OR
// CEGetFromDll.cpp: implementation of the CEGetFromDll class.
#include "stdafx.h"

#include "CEGetFromDll.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

CEGetFromDll::CEGetFromDll(LPCWSTR name) {
  OpenDll(name);
}

CEGetFromDll::~CEGetFromDll() {
  CloseDll();
}

void CEGetFromDll::OpenDll(LPCWSTR name) {
  inst_ = ::LoadLibrary(name);
}

void CEGetFromDll::CloseDll() {
  ::FreeLibrary(inst_);
}

FARPROC CEGetFromDll::GetProcAddress(LPCSTR name) {
  return ::GetProcAddress(inst_, name);
}
