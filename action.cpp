// Document modified at : Sunday, March 21, 2010 3:28:59 PM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"

#include "action.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

Action::Action(TYPE_ENTRY entryType) : Entry(entryType) {
  readOnly = TRUE;
  m_dwordActionErrors = 0;

  Core()->GetLanguage()->GetString(0x80, BYTE(entryType + 1), &alias);
  Core()->GetLanguage()->GetString(0x80, BYTE(entryType + 2), &description);
}

Action::~Action() {
}
