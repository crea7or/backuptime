// Document modified at : Sunday, May 02, 2010 7:36:26 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CEAction7Zip.h: interface for the CEAction7Zip class.
#pragma once

#include "CEAction.h"

class CEAction7Zip : public CEAction, public CEAdvancedFilter
{
public:
  CEAction7Zip();
  virtual ~CEAction7Zip();

  CEAction7Zip& operator=( const CEAction7Zip& actionObject );
  CEAction7Zip( const CEAction7Zip &actionObject );

  LPENTRY GetNewCopy();

  BOOL StartAction();
  BOOL Edit( DWORD );

  LPFOLDERSCONTAINER CEAction7Zip::GetSourceFolders()
  {
    return &m_ceSourceFolders;
  }

  LPFOLDERSCONTAINER CEAction7Zip::GetDestinationFolders()
  {
    return &m_ceDestinationFolders;
  }

  virtual BOOL Serialize( CArchive* lp_mfcArchive );
  virtual bool Save( picojson::object& entryObject );
  virtual bool Load( picojson::object& entryObject );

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

  CEFoldersContainer m_ceSourceFolders;
  CEFoldersContainer m_ceDestinationFolders;

  CEAction7Zip* mp_ceParentCopy;

  DWORD64 m_dword64CopiedFiles;
  DWORD64 m_dword64NotCopiedFiles;
  DWORD64 m_dword64CopiedSize;

};


typedef CEAction7Zip* LPACTION7ZIP;