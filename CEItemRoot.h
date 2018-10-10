// Document modified at : Sunday, May 09, 2010 1:57:43 AM , by user : Pavel Sokolov , from computer : CREA7OR
// CEItemRoot.h: interface for the CEItemRoot class.
#pragma once


#include "CEItemFolder.h"


class CEItemRoot : public CEItemFolder
{
public:
  CEItemRoot( LPFOLDER lp_ceFolder = NULL );
  virtual ~CEItemRoot();

  virtual void GetMostHighSize( DWORD64* lp_dword64size );
  virtual DWORD64 GetSize();
  BOOL RemoveItemsLocaly( const TYPE_ITEM l_enType, BOOL l_boolRemoveReadOnly, CEActionDelete* lp_ceActionDelete );
  DWORD64 GetTypesCount( const TYPE_ITEM l_enType );

  void SetUp( LPFOLDER lp_ceFolder, BOOL l_boolEnumerate = TRUE );
  virtual BOOL CreateLocaly( LPCTSTR lp_strFolderName );
  virtual BOOL ActionZip( const LP7ZIP lp_ce7ZipFile, CEAction7Zip* lp_ceAction );
  virtual BOOL ActionCopy( CEItemRoot* lp_ceItemRoot, CEActionCopy* lp_ceAction );

  LPFILTERSCONTAINER GetFilters();



protected:

  LPFOLDER GetOwner()
  {
    return mp_ceOwnerFolder;
  };
  virtual BOOL AddItem( const LPITEM lp_ceItem )
  {
    m_caItems.Add( lp_ceItem );
    return TRUE;
  };
  void RemoveAll()
  {
    m_caItems.SelfRemoveAll();
  };

  CEOArray < LPITEM > m_caItems;
  LPFOLDER mp_ceOwnerFolder;

};

typedef CEItemRoot* LPITEMROOT;

