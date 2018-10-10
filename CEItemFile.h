// Document modified at : Sunday, May 09, 2010 4:29:08 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CEItemFile.h: interface for the CEItemFile class.
#pragma once

#include "CEItem.h"

class CEItemFile : public CEItem
{
public:
  CEItemFile( CEItemFolder* lp_ceParentItemFolder = NULL );
  virtual ~CEItemFile();

  virtual BOOL RemoveLocaly( BOOL l_boolRemoveReadOnly, CEActionDelete* lp_ceActionDelete );

  virtual BOOL ActionCopy( CEItemRoot* lp_ceItemRoot, CEActionCopy* lp_ceAction );
  virtual BOOL ActionZip( const LP7ZIP lp_ce7ZipFile, CEAction7Zip* lp_ceAction );


protected:


};

typedef CEItemFile* LPITEMFILE;
