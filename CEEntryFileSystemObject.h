// Document modified at : Friday, January 17, 2003 10:18:36 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CEEntryFileSystemObject.h: interface for the CEEntryFileSystemObject class.
#pragma once

#include "CEEntry.h"

class CEEntryFileSystemObject : public CEEntry
{
public:
  CEEntryFileSystemObject();
  virtual ~CEEntryFileSystemObject();

  DWORD GetAttributes()
  {
    return m_dwordAttributes;
  };
  void SetAttributes( DWORD l_dwordAttributes )
  {
    m_dwordAttributes = l_dwordAttributes;
  };

protected:

  DWORD m_dwordAttributes;

};
