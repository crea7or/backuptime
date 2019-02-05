// Document modified at : Sunday, December 01, 2002 02:54:09 AM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "abstract_container.h"
#include "CEFolder.h"
#include "CEListCtrl.h"

class CEFoldersContainer : public AbstractContainer
{
public:
  CEFoldersContainer();
  virtual ~CEFoldersContainer();

  CEFoldersContainer& operator=( const CEFoldersContainer& l_ceContainer );
  CEFoldersContainer( const CEFoldersContainer& l_ceContainer );

  void AddListCtrlColumns( LPELISTCTRL llstCtrlPtr, const BOOL l_boolTwoColumns = TRUE );

  void SetColumnsWidth( LPELISTCTRL llstCtrlPtr, int = 0 );

  void ContextMenu( const LPELISTCTRL llstCtrlPtr, CWnd* lp_mfcWnd );
  virtual LPENTRY GetNew( const TYPE_ENTRY );

};

typedef CEFoldersContainer* LPFOLDERSCONTAINER;
