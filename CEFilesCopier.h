// Document modified at : Sunday, April 25, 2010 7:33:38 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CEFilesCopier.h: interface for the CEFilesCopier class.
#pragma once

#include "CEMemoryBuffer.h"
#include "CEItemFile.h"
#include "CEItemRoot.h"

struct FILESCOPIERITEM
{
  LPITEMFILE mp_ceItemFileToCopy;
  LPITEMROOT mp_ceItemRoot;
};
typedef FILESCOPIERITEM* LPFILESCOPIERITEM;


class CEFilesCopier
{
public:
  CEFilesCopier();
  virtual ~CEFilesCopier();


  void StartFilesCopier();
  BOOL AddFile( LPITEMFILE lp_ceItem, LPITEMROOT lp_ceItemRoot );
  void EndFilesCopier();

  LPMEMORYBUFFER GetMemoryBuffer()
  {
    return &m_ceBuffer;
  }
  BOOL GetCopyFileAccessRights()
  {
    return m_boolCopyFileAccessRights;
  }
  void SetCopyFileAccessRights( BOOL l_boolCopy )
  {
    m_boolCopyFileAccessRights = l_boolCopy;
  }

  BOOL FlushBuffers();
  void ClearBuffer();

private:

  DWORD m_dwordFreeSpaceInBuffer;
  BOOL m_boolCopyFileAccessRights;
  CEPtrAutoArray < LPFILESCOPIERITEM > m_ceFiles;
  CEMemoryBuffer m_ceBuffer;

};

typedef CEFilesCopier* LPFILESCOPIER;

