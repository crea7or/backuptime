// Document modified at : Sunday, March 21, 2010 3:28:59 PM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"

#include "action.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

Action::Action(EntryType entry_type) : Entry(entry_type) {
  read_only_ = TRUE;
  action_errors_ = 0;

  Core()->GetLanguage()->GetString(LNG_GROUP_ENTRY_NAMES, BYTE(entry_type + 1), &alias_);
  Core()->GetLanguage()->GetString(LNG_GROUP_ENTRY_NAMES, BYTE(entry_type + 2), &description_);
}

Action::~Action() {
}
