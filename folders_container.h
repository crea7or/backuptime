// Document modified at : Sunday, December 01, 2002 02:54:09 AM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "abstract_container.h"
#include "files_folder.h"
#include "list_control.h"
#include "event.h"

class FoldersContainer : public AbstractContainer
{
public:
  FoldersContainer();
  virtual ~FoldersContainer();

  void AddListCtrlColumns( LPELISTCTRL listCtrlPtr, const BOOL twoColumns = TRUE );
  void SetColumnsWidth( LPELISTCTRL listCtrlPtr, int = 0 );

  void ContextMenu( const LPELISTCTRL listCtrlPtr, CWnd* mfcWndPtr );
  virtual LPENTRY GetNew( const TYPE_ENTRY );

  void SetEventData( const EVENT_RESULT& value );

};

typedef FoldersContainer* LPFOLDERSCONTAINER;
