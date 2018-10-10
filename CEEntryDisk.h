// Document modified at : Friday, January 17, 2003 03:53:30 AM , by user : Pavel Sokolov , from computer : CREA7OR
// CEEntryDisk.h: interface for the CEEntryDisk class.
#pragma once

#include "CEEntryFolder.h"

class CEEntryDisk : public CEEntryFolder
{
public:
  CEEntryDisk();
  virtual ~CEEntryDisk();

};

typedef CEEntryDisk* LPENTRYDISK;
