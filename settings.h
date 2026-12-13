// Document modified at : Wednesday, July 24, 2002 09:42:06 PM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

class CESettings
{
public:
  CESettings( LPCWSTR lp_strSection );
  virtual ~CESettings();

  virtual BOOL SaveSettings() = 0;
  virtual BOOL LoadSettings() = 0;

protected:

  CString m_csSection;

};
