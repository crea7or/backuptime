// Document modified at : Thursday, December 25, 2008 1:24:15 AM , by user : Pavel Sokolov , from computer : CREA7OR
// file_error.h: interface for the CEFileError class.
#pragma once

#include "error.h"

class CEFileError : public CEError
{
public:
  CEFileError( LPCWSTR lp_strFile = NULL, LPCWSTR lp_strFunc = NULL );
  virtual ~CEFileError();
};
