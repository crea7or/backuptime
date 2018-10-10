// Document modified at : Tuesday, September 17, 2002 10:11:36 PM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

class CEError
{
public:
  CEError();
  virtual ~CEError();
  void ShowError( DWORD l_dwordError = 0xFFFFFFFF );
  void GetErrorString( LPSTRING lp_csString );

};
