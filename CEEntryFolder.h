// Document modified at : Friday, January 17, 2003 07:49:54 AM , by user : Pavel Sokolov , from computer : CREA7OR
// CEEntryFolder.h: interface for the CEEntryFolder class.
#pragma once

#include "CEEntryFileSystemObject.h"

class CEEntryFolder : public CEEntryFileSystemObject
{
public:
  CEEntryFolder();
  virtual ~CEEntryFolder();

};

typedef CEEntryFolder* LPENTRYFOLDER;
