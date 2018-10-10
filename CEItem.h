// Document modified at : Sunday, May 09, 2010 4:31:25 AM , by user : Pavel Sokolov , from computer : CREA7OR
// CEItem.h: interface for the CEItem class.
#pragma once

class CEItemFolder;
class CEItemRoot;

#include "7zip/CE7Zip.h"

enum TYPE_ITEM
{
  TYPE_ITEM_NULL = 0,
  TYPE_ITEM_FILE = 1,
  TYPE_ITEM_FOLDER = 2,
  TYPE_ITEM_ROOT = 3
};

class CEActionCopy;
class CEAction7Zip;

class CEItem
{
public:


  enum COPY_FLAGS
  {
    CCF_ONLY_NEW = 0x0001,
    CCF_IF_SIZE = 0x0002
  };

  CEItem( CEItemFolder* lp_ceParentItemFolder = NULL );
  virtual ~CEItem();

  void SetFindData( WIN32_FIND_DATA* lp_stFindFileData );

  virtual DWORD64 GetSize()
  {
    return 0;
  };

  virtual void SetSize( DWORD64 )
  {};
  LPCTSTR GetName()
  {
    return m_csName;
  };
  void SetName( LPCTSTR lp_strName )
  {
    m_csName = lp_strName;
  };
  LPCTSTR GetPath()
  {
    return m_csPath;
  };
  void SetPath( LPCTSTR lp_strPath )
  {
    m_csPath = lp_strPath;
  };
  DWORD GetAttributes()
  {
    return m_dwordAttributes;
  };
  void SetAttributes( DWORD l_dwordAttributes )
  {
    m_dwordAttributes = l_dwordAttributes;
  };
  FILETIME GetLastWriteTime()
  {
    return m_ftLastWriteTime;
  };

  void SetLastWriteTime( FILETIME l_ftLastWriteTime )
  {
    m_ftLastWriteTime = l_ftLastWriteTime;
  };
  CEItemFolder* GetParentFolder()
  {
    return mp_ceParentItemFolder;
  };
  void SetParentFolder( CEItemFolder* lp_ceParentItemFolder )
  {
    mp_ceParentItemFolder = lp_ceParentItemFolder;
  };
  TYPE_ITEM GetType()
  {
    return m_enType;
  };
  virtual void GetMostHighSize( DWORD64* lp_dword64size )
  {
    if ( GetSize() > *lp_dword64size )
    {
      *lp_dword64size = GetSize();
    }
  }

  void GetPath( LPSTRING lp_csString );
  void GetPathByRoot( LPSTRING lp_csString, CEItemRoot* lp_ceItemRoot );
  void GetRelativePath( LPSTRING lp_csString );

  virtual BOOL ActionZip( const LP7ZIP lp_ce7ZipFile, CEAction7Zip* lp_ceAction ) = 0;
  virtual BOOL ActionCopy( CEItemRoot* lp_ceItemRoot, CEActionCopy* lp_ceAction ) = 0;
  virtual BOOL RemoveLocaly( BOOL, CEActionDelete* ) = 0;
  //	{
  //		return FALSE;
  //	};

  BOOL IsAccessible();

protected:

  CEItemFolder* mp_ceParentItemFolder;
  FILETIME m_ftLastWriteTime;
  DWORD m_dwordAttributes;
  CString m_csName;
  CString m_csPath;
  TYPE_ITEM m_enType;

};

typedef CEItem* LPITEM;

