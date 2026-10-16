// Document modified at : Sunday, January 24, 2010 4:10:59 AM , by user : Pavel Sokolov , from computer : CREA7OR
// CEGetFromDll.h: interface for the CEGetFromDll class.
#pragma once

class CEGetFromDll {
 public:

  CEGetFromDll(LPCWSTR name);
  ~CEGetFromDll();

  void OpenDll(LPCWSTR name);
  void CloseDll();

  FARPROC GetProcAddress(LPCSTR name);

 protected:

  HINSTANCE inst_;
};

using CEGetFromDllPointer = CEGetFromDll*;
