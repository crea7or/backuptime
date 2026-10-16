// Document modified at : Tuesday, September 17, 2002 10:00:33 PM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"

#include "CEError.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

CEError::CEError() {
}

CEError::~CEError() {
}

void CEError::ShowError(DWORD error) {
  CString error_text;
  if (error == 0xFFFFFFFF) {
    GetErrorString(&error_text);
  } else {
    Core()->GetLanguage()->GetString(HIBYTE(error), LOBYTE(error), &error_text);
  }
  if (!error_text.IsEmpty()) {
    Core()->GetMessages()->AddMessage(error_text, MICON_ERROR);
  }
}

void CEError::GetErrorString(StringPointer text_output) {
  DWORD error = GetLastError();
  TCHAR msg_buf[1024];
  FormatMessage(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
                NULL,
                error,
                MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
                msg_buf,
                1023,
                NULL);
  *text_output = msg_buf;
}
