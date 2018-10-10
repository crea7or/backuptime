// Document modified at : Wednesday, May 05, 2010 11:44:17 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CEActionCopy.h: interface for the CEActionCopy class.
#pragma once

#include "CEAction.h"
#include "CEAdvancedFilter.h"


class CEActionCopy : public CEAction, public CEAdvancedFilter
{
public:
  CEActionCopy();
  virtual ~CEActionCopy();

  CEActionCopy& operator=( const CEActionCopy& l_ceAction );
  CEActionCopy( const CEActionCopy &l_ceAction );

  LPENTRY GetNewCopy();

  BOOL StartAction();
  BOOL Edit( DWORD );

  virtual BOOL Serialize( CArchive* lp_mfcArchive );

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

  //	BOOL NeedToCopy( LPITEM lp_ceItem, LPITEMROOT lp_ceItemRoot );
  CEActionCopy* mp_ceParentCopy;


  //	BOOL m_boolOnlyNewAndModified;
  //	BOOL m_boolCopyFileAccessRights;
  //	DWORD m_dwordCopyFullSourceEveryValue;
  //	DWORD m_dwordCopyFullSourceEveryType;
  //	DWORD m_dwordBackupsSinceFullSource;
  //	FILETIME m_stTimeOfLastBackup;

    // local, precalculated value
  //	BOOL m_boolNextFullBackup;
  BOOL m_boolUnusedOption;

  DWORD64 m_dword64CopiedFiles;
  DWORD64 m_dword64NotCopiedFiles;
  DWORD64 m_dword64CopiedSize;


  CEFoldersContainer m_ceSourceFolders;
  CEFoldersContainer m_ceDestinationFolders;

};

typedef CEActionCopy* LPACTIONCOPY;