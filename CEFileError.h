// Document modified at : Thursday, December 25, 2008 1:24:15 AM , by user : Pavel Sokolov , from computer : CREA7OR
// CEFileError.h: interface for the CEFileError class.
#pragma once

#include "CEError.h"

class CEFileError : public CEError {
 public:

  CEFileError(LPCWSTR lp_strFile = NULL, LPCWSTR lp_strFunc = NULL);
  virtual ~CEFileError();
};
