// Document modified at : Sunday, December 01, 2002 02:54:09 AM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "CEAbstractContainer.h"
#include "CEFolder.h"
#include "CEListCtrl.h"

class CEActionFTP;

class CEFoldersContainer : public CEAbstractContainer  
{
public:
	CEFoldersContainer();
	virtual ~CEFoldersContainer();

	CEFoldersContainer& operator=(const CEFoldersContainer& l_ceContainer );
	CEFoldersContainer( const CEFoldersContainer &l_ceContainer );

//	virtual int AddNew( const TYPE_ENTRY, const DWORD l_dwordValue = 0, const LPELISTCTRL lp_ceListCtrl = NULL );

	void AddListCtrlColumns( LPELISTCTRL lp_ceListCtrl  , const BOOL l_boolTwoColumns = TRUE );

	void SetColumnsWidth( LPELISTCTRL lp_ceListCtrl, int = 0  );

	void ContextMenu(  const LPELISTCTRL lp_ceListCtrl ,  CWnd* lp_mfcWnd );
	virtual LPENTRY GetNew( const TYPE_ENTRY );

};




typedef CEFoldersContainer* LPFOLDERSCONTAINER;
