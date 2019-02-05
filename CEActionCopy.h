// Document modified at : Wednesday, May 05, 2010 11:44:17 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CEActionCopy.h: interface for the CEActionCopy class.
#pragma once

#include "action.h"
#include "advanced_filter.h"


class CEActionCopy : public Action, public AdvancedFilter
{
public:
  CEActionCopy();
  virtual ~CEActionCopy();

  CEActionCopy& operator=( const CEActionCopy& actionObject );
  CEActionCopy( const CEActionCopy &actionObject );

  LPENTRY GetNewCopy();

  BOOL StartAction();
  BOOL Edit( DWORD );

  virtual BOOL Serialize( CArchive* mfcArchivePtr );
  virtual bool Save( picojson::object& entryObject );
  virtual bool Load( picojson::object& entryObject );

  LPFOLDERSCONTAINER GetSourceFolders()
  {
    return &m_ceSourceFolders;
  }

  LPFOLDERSCONTAINER GetDestinationFolders()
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

protected:

  CEActionCopy* mp_ceParentCopy;

  BOOL m_boolUnusedOption;

  DWORD64 m_dword64CopiedFiles;
  DWORD64 m_dword64NotCopiedFiles;
  DWORD64 m_dword64CopiedSize;

  CEFoldersContainer m_ceSourceFolders;
  CEFoldersContainer m_ceDestinationFolders;
};

typedef CEActionCopy* LPACTIONCOPY;
