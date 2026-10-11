// Document modified at : Sunday, January 24, 2010 4:10:59 AM , by user : Pavel Sokolov , from computer : CREA7OR
// CEGetFromDll.h: interface for the CEGetFromDll class.
#pragma once

class CEGetFromDll {
 public:

  CEGetFromDll(LPCWSTR lp_strName);
  ~CEGetFromDll();

  void OpenDll(LPCWSTR lp_strName);
  void CloseDll();

  FARPROC GetProcAddress(LPCSTR lp_strName);

 protected:

  HINSTANCE m_hInst;
};

typedef CEGetFromDll* LPRUNFROMDLL;
