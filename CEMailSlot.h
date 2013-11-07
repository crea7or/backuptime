// Document modified at : Thursday, May 13, 2010 9:17:54 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CEMailSlot.h: interface for the CEMailSlot class.
#pragma once

#include "CEMailSlotMessage.h"

class CEMailSlot  
{
public:
	CEMailSlot( LPCTSTR lp_strName = NULL );
	~CEMailSlot();
	
	BOOL CreateReceiver();
	void DestroyReceiver();

	BOOL Send( LPCTSTR lp_strRecepient, LPCTSTR lp_strText );
	BOOL Send( const LPMAILSLOTMESSAGE lp_ceMSMessage, LPCTSTR lp_strRecepient );
	BOOL Receive( const LPMAILSLOTMESSAGE lp_ceMSMessage );

	void SetName(  LPCTSTR lp_strName );

protected:
	
	CString m_csSlotName;
	HANDLE m_hReceiver;

};


typedef CEMailSlot* LPMAILSLOT;
