// Document modified at : Sunday, March 21, 2010 5:10:43 AM , by user : Pavel Sokolov , from computer : CREA7OR
// CEActionsContainer.h: interface for the CEActionsContainer class.
#pragma once

#include "CEAbstractContainer.h"
#include "CEActionCopy.h"
#include "CEActionExecute.h"
#include "CEActionSendMessage.h"
#include "CEActionShowMessage.h"
#include "CEActionPlaySound.h"
#include "CEActionDelete.h"
//#include "CEActionFTPUpload.h"
#include "CEAction7Zip.h"
#include "CEActionPause.h"
#include "CEActionPower.h"

class CESchedule;

class CEActionsContainer : public CEAbstractContainer
{
public:
	CEActionsContainer();
	virtual ~CEActionsContainer();

	CEActionsContainer& operator=(const CEActionsContainer& l_ceActionsContainer );
	CEActionsContainer( const CEActionsContainer &l_ceActionsContainer );

	void MoveUpAction( const LPELISTCTRL lp_ceListCtrl );

	void AddListCtrlColumns( CEListCtrl* lp_ceListCtrl , const BOOL l_boolTwoColumns = TRUE );
	virtual void SetColumnsWidth( LPELISTCTRL, int = 0  );
	void StartActions( LPCTSTR lp_strName );
	virtual LPENTRY GetNew( const TYPE_ENTRY );

	DWORD m_dwordScheduleTime;
	DWORD m_dwordActionTime;

};

typedef CEActionsContainer* LPACTIONSCONTAINER;