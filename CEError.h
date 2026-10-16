// Document modified at : Tuesday, September 17, 2002 10:11:36 PM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

class CEError {
 public:

  CEError();
  virtual ~CEError();
  void ShowError(DWORD error = 0xFFFFFFFF);
  void GetErrorString(StringPointer text_output);
};
