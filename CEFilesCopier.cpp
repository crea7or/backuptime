// Document modified at : Sunday, April 25, 2010 8:07:51 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CEFilesCopier.cpp: implementation of the CEFilesCopier class.
#include "stdafx.h"
#include "CEFilesCopier.h"


#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

CEFilesCopier::CEFilesCopier()
{
  ClearBuffer();
}

CEFilesCopier::~CEFilesCopier()
{}

void CEFilesCopier::ClearBuffer()
{
  m_dwordFreeSpaceInBuffer = m_ceBuffer.GetBufferSize();
  m_ceBuffer.FillMemoryWith( 0 );
}

BOOL CEFilesCopier::AddFile( LPITEMFILE lp_ceItem, LPITEMROOT lp_ceItemRoot )
{
  BOOL l_boolCopyResult = FALSE;

  DWORD64 l_dword64NotCopiedFileSize;
  DWORD64 l_dwordPositionInBuffer;
  DWORD l_dwordSizeToAdd, l_dwordOpSize;
  CString l_csFromFile, l_csToFile;


  LPBYTE lp_byteBuffer;
  LPFILESCOPIERITEM lp_stFileCopyItem;

  lp_ceItem->GetPath( &l_csFromFile );
  lp_ceItem->GetPathByRoot( &l_csToFile, lp_ceItemRoot );


  if ( m_ceFiles.GetSize() > 1024 * 256 )
  {
    FlushBuffers();
  }


  CEFile l_ceFile;
  l_boolCopyResult = l_ceFile.Open( l_csFromFile, CEFile::eModeRead | CEFile::eShareDenyWrite | CEFile::eModeNoTruncate );
  if ( l_boolCopyResult )
  {
    l_dword64NotCopiedFileSize = l_ceFile.GetLength();
    lp_ceItem->SetSize( l_dword64NotCopiedFileSize );

    // cleanup buffer if there is no space
    if (( l_dword64NotCopiedFileSize > m_dwordFreeSpaceInBuffer ) && ( m_dwordFreeSpaceInBuffer < m_ceBuffer.GetBufferSize()))
    {
      FlushBuffers();
    }

    if ( l_dword64NotCopiedFileSize > m_dwordFreeSpaceInBuffer )
    {
      // copy one file
      l_ceFile.Close();
      l_boolCopyResult = CEFile::CopyFile( l_csFromFile, l_csToFile, GetCopyFileAccessRights(), m_ceBuffer.GetBuffer(), m_ceBuffer.GetBufferSize());
    }
    else
    {
      l_dwordSizeToAdd = DWORD( l_dword64NotCopiedFileSize );
      // copy file to the buffer
      l_dwordPositionInBuffer = m_ceBuffer.GetBufferSize() - m_dwordFreeSpaceInBuffer;
      lp_byteBuffer = m_ceBuffer.GetBuffer() + l_dwordPositionInBuffer;

      l_boolCopyResult = l_ceFile.Read( lp_byteBuffer, l_dwordSizeToAdd, &l_dwordOpSize );
      l_ceFile.Close();

      if ( l_boolCopyResult )
      {
        m_dwordFreeSpaceInBuffer -= l_dwordSizeToAdd;
        lp_stFileCopyItem = new FILESCOPIERITEM;
        lp_stFileCopyItem->mp_ceItemRoot = lp_ceItemRoot;
        lp_stFileCopyItem->mp_ceItemFileToCopy = lp_ceItem;
        m_ceFiles.Add( lp_stFileCopyItem );
      }
    }
  }
  return l_boolCopyResult;
}


BOOL CEFilesCopier::FlushBuffers()
{
  BOOL l_boolResult = TRUE, l_boolCopy, l_boolReadOnlyReset;
  LPFILESCOPIERITEM lp_stFileCopyItem;
  CString l_csFromFile, l_csToFile;
  CEFile l_ceFromFile, l_ceToFile;
  CString l_csError, l_csTemp;
  WIN32_FIND_DATA l_stToFile;
  DWORD l_dwordOpenFlags, l_dwordOpSize;

  LPBYTE lp_byteBuffer = m_ceBuffer.GetBuffer();

  while ( m_ceFiles.GetSize() > 0 )
  {
    lp_stFileCopyItem = m_ceFiles.GetAt( 0 );
    m_ceFiles.RemoveAt( 0 );
    l_csFromFile.Empty();
    l_csToFile.Empty();

    lp_stFileCopyItem->mp_ceItemFileToCopy->GetPath( &l_csFromFile );
    lp_stFileCopyItem->mp_ceItemFileToCopy->GetPathByRoot( &l_csToFile, lp_stFileCopyItem->mp_ceItemRoot );

    l_boolReadOnlyReset = FALSE;
    l_dwordOpenFlags = CEFile::eModeReadWrite | CEFile::eShareExclusive;

    if ( CEFile::GetStatus( l_csToFile, &l_stToFile ) == FALSE )
    {
      // we should create file
      l_dwordOpenFlags |= CEFile::eModeCreate;

      if (( l_stToFile.dwFileAttributes & FILE_ATTRIBUTE_READONLY ) > 0 )
      {
        // Read Only should be reset
        if ( CEFile::SetFileAttributes( l_csToFile, l_stToFile.dwFileAttributes & ~FILE_ATTRIBUTE_READONLY ))
        {
          l_boolReadOnlyReset = TRUE;
        }
        else
        {
          l_boolCopy = FALSE;
          CEFileError l_ceError( l_csToFile );
        }
      }
    }

    if ( l_ceFromFile.Open( l_csFromFile, CEFile::eModeRead | CEFile::eShareDenyNone ))
    {
      if ( l_ceToFile.Open( l_csToFile, l_dwordOpenFlags, l_ceFromFile.GetHandle()))
      {
        // set lenght may be neccessary for a class 3 security
        l_boolResult = l_ceToFile.Write( lp_byteBuffer, DWORD( lp_stFileCopyItem->mp_ceItemFileToCopy->GetSize()), &l_dwordOpSize );


        if ( l_boolResult )
        {
          l_boolResult = CEFile::CopyFileAttributes( &l_ceFromFile, &l_ceToFile, GetCopyFileAccessRights());
        }
        else
        {
          if ( l_boolReadOnlyReset )
          {
            CEFile::SetFileAttributes( l_csToFile, l_stToFile.dwFileAttributes );
          }
        }

        l_ceToFile.Close();

      }
      l_ceFromFile.Close();
    }

    // HIGHLY IMPORTANT
    lp_byteBuffer = lp_byteBuffer + DWORD( lp_stFileCopyItem->mp_ceItemFileToCopy->GetSize());
    //

  }; // while more files


  ClearBuffer();


  return l_boolResult;
}