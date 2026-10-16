// Document modified at : Thursday, December 25, 2008 1:24:14 AM , by user : Pavel Sokolov , from computer : CREA7OR
// CEFileError.cpp: implementation of the CEFileError class.
#include "stdafx.h"

#include "CEFileError.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

CEFileError::CEFileError(LPCWSTR file, LPCWSTR func) {
  CString error_text, temporary_text, system_error;
  Core()->GetLanguage()->GetString(LNG_MESSAGE_OPERATION_WITH_THE_FILE_HAS_BEEN_FAILED_BECAUSE, &temporary_text);
  GetErrorString(&system_error);
  error_text.Format(temporary_text, file, system_error.GetString());
  if (func != NULL) {
    error_text += L"Function: ";
    error_text += func;
  }
  Core()->GetMessages()->AddMessage(error_text, MICON_ERROR);
}

CEFileError::~CEFileError() {
}
