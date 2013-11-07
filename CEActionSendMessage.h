// Document modified at : Sunday, March 21, 2010 5:09:00 AM , by user : Pavel Sokolov , from computer : CREA7OR
// CEActionSendMessage.h: interface for the CEActionSendMessage class.
#pragma once

#include "CEAction.h"

class CEActionSendMessage : public CEAction  
{
public:
	CEActionSendMessage();
	virtual ~CEActionSendMessage();

	CEActionSendMessage& operator=(const CEActionSendMessage& l_ceAction );
	CEActionSendMessage( const CEActionSendMessage &l_ceAction );

	virtual BOOL Serialize( CArchive* lp_mfcArchive );
	LPENTRY GetNewCopy();

	BOOL StartAction();
	BOOL Edit( DWORD );


	LPCTSTR CEActionSendMessage::GetText()
	{
		return m_csText;
	}
	
	void CEActionSendMessage::SetText( LPCTSTR lp_strText )
	{
		m_csText = lp_strText;
	}


protected:

	CString m_csText;

};

typedef CEActionSendMessage* LPACTIONSENDMESSAGE;

