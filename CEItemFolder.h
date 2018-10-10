// Document modified at : Sunday, May 09, 2010 4:31:25 AM , by user : Pavel Sokolov , from computer : CREA7OR
// CEItemFolder.h: interface for the CEItemFolder class.
#pragma once

#include "CEItem.h"

class CEItemFolder : public CEItem
{
public:
  CEItemFolder( CEItemFolder* lp_ceParentItemFolder = NULL );
  virtual ~CEItemFolder();

  virtual BOOL CreateLocaly( LPCTSTR lp_strFolderName );
  virtual BOOL RemoveLocaly( BOOL l_boolRemoveReadOnly, CEActionDelete* lp_ceActionDelete );
  virtual BOOL ActionCopy( CEItemRoot* lp_ceItemRoot, CEActionCopy* lp_ceAction );
  virtual BOOL ActionZip( const LP7ZIP /*lp_ce7ZipFile*/, CEAction7Zip* /*lp_ceAction*/ )
  {
    return TRUE;
  }

  void EnumLocalFolder( BOOL l_boolEnumerateSubFolders = TRUE );

protected:

  CEItemFolder* GetRoot();

  virtual BOOL AddItem( const LPITEM lp_ceItem );

};

typedef CEItemFolder* LPITEMFOLDER;

