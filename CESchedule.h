// Document modified at : Thursday, May 13, 2010 9:14:32 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CESchedule.h: interface for the CESchedule class.
#pragma once

#include "CEImages.h"
#include "CEEntry.h"
#include "CEActionsContainer.h"
#include "CEEventsContainer.h"

class CESchedule  : public CEEntry
{
public:
	CESchedule();
	virtual ~CESchedule();

	LPENTRY GetNewCopy();

	BOOL GetListDispInfo( LVITEM* lp_mfcListItem );
	virtual int GetImage();
	
	BOOL Edit( DWORD l_dwordValue = 0 );

	BOOL Check( const LPTIME lp_mfcTime );
	void StartActions();

	LPACTIONSCONTAINER GetActions();
	LPEVENTSCONTAINER GetEvents();

	virtual BOOL Serialize( CArchive* lp_mfcArchive );

	BOOL IsDeleteAfterEvent()
	{
		return m_boolDeleteAfterEvent;
	};
	void SetDeleteAfterEvent( BOOL l_boolDeleteAfterEvent )
	{
		m_boolDeleteAfterEvent = l_boolDeleteAfterEvent;
	};

protected:

	CTime m_mfcLastActivationTime;
	BOOL m_boolDeleteAfterEvent;
	DWORD m_dwordTicks;
	
	CEActionsContainer m_ceActions;
	CEEventsContainer m_ceEvents;

};


typedef CESchedule* LPSCHEDULE;
