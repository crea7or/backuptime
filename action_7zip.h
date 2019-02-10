// Document modified at : Sunday, May 02, 2010 7:36:26 PM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "action.h"

class Action7zip : public Action, public AdvancedFilter
{
public:
  Action7zip();
  virtual ~Action7zip();

  Action7zip& operator=( const Action7zip& actionObject );
  Action7zip( const Action7zip &actionObject );

  LPENTRY GetNewCopy();

  BOOL StartAction();
  BOOL Edit( DWORD );

  LPFOLDERSCONTAINER Action7zip::GetSourceFolders()
  {
    return &m_ceSourceFolders;
  }

  LPFOLDERSCONTAINER Action7zip::GetDestinationFolders()
  {
    return &m_ceDestinationFolders;
  }

  void CountFileCopied()
  {
    m_dword64CopiedFiles++;
  }
  void CountFileNotCopied()
  {
    m_dword64NotCopiedFiles++;
  }
  void AddCopiedSize( DWORD64 l_dword64Size )
  {
    m_dword64CopiedSize += l_dword64Size;
  }

  virtual BOOL Serialize( CArchive* mfcArchivePtr );
  virtual bool Save( picojson::object& entryObject );
  virtual bool Load( picojson::object& entryObject );

protected:

  CEFoldersContainer m_ceSourceFolders;
  CEFoldersContainer m_ceDestinationFolders;

  Action7zip* mp_ceParentCopy;

  DWORD64 m_dword64CopiedFiles;
  DWORD64 m_dword64NotCopiedFiles;
  DWORD64 m_dword64CopiedSize;
};

typedef Action7zip* LPACTION7ZIP;
