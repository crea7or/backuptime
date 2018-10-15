// Document modified at : Wednesday, February 07, 2007 12:55:10 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CEActionDelete.h: interface for the CEActionDelete class.
#pragma once

#include "CEAction.h"

class CEActionDelete : public CEAction
{
public:
  CEActionDelete();
  virtual ~CEActionDelete();

  CEActionDelete& operator=( const CEActionDelete& actionObject );
  CEActionDelete( const CEActionDelete& actionObject );

  LPENTRY GetNewCopy();

  BOOL StartAction();
  BOOL Edit( DWORD );

  LPFOLDERSCONTAINER GetSourceFolders()
  {
    return &m_ceSourceFolders;
  };

  BOOL GetOptionDeleteFolders()
  {
    return m_boolDeleteFolders;
  };

  void SetOptionDeleteFolders( const BOOL l_boolDeleteFolders )
  {
    m_boolDeleteFolders = l_boolDeleteFolders;
  };

  BOOL GetOptionDeleteReadOnly()
  {
    return m_boolDeleteReadOnly;
  }

  void SetOptionDeleteReadOnly( const BOOL l_boolDelereReadOnly )
  {
    m_boolDeleteReadOnly = l_boolDelereReadOnly;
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

  virtual BOOL Serialize( CArchive* lp_mfcArchive );
  virtual bool Save( picojson::object& entryObject );
  virtual bool Load( picojson::object& entryObject );

protected:

  DWORD64 m_dword64CopiedFiles;
  DWORD64 m_dword64NotCopiedFiles;
  DWORD64 m_dword64CopiedSize;

  CEFoldersContainer m_ceSourceFolders;
  BOOL m_boolDeleteFolders;
  BOOL m_boolDeleteReadOnly;

};

typedef CEActionDelete* LPACTIONDELETE;
