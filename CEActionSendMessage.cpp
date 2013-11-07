// Document modified at : Sunday, March 21, 2010 5:08:41 AM , by user : Pavel Sokolov , from computer : CREA7OR
// CEActionSendMessage.cpp: implementation of the CEActionSendMessage class.
#include "stdafx.h"
#include "CEActionSendMessage.h"
#include "CEActionSendMessageDlg.h"
#include "CEMailSlot.h"
#include "CEMailSlotMessage.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[]=__FILE__;
#define new DEBUG_NEW
#endif

CEActionSendMessage::CEActionSendMessage() : CEAction( TYPE_ACTION_SENDMESSAGE )
{
}

CEActionSendMessage::~CEActionSendMessage()
{
}

CEActionSendMessage::CEActionSendMessage( const CEActionSendMessage &l_ceAction ) // copy
{ 
	*this = l_ceAction;
}

CEActionSendMessage& CEActionSendMessage::operator=(const CEActionSendMessage & l_ceAction )
{
	CEEntry::operator =( l_ceAction );
	m_csText = l_ceAction.m_csText;
	return *this;
}

BOOL CEActionSendMessage::Serialize( CArchive* lp_mfcArchive )
{
	BOOL l_boolResult = TRUE;
	l_boolResult = CEEntry::Serialize( lp_mfcArchive );
	if ( lp_mfcArchive->IsStoring())
	{
		*lp_mfcArchive << m_csText;
	}
	else
	{
		*lp_mfcArchive >> m_csText;
	}
	return l_boolResult;
}

LPENTRY CEActionSendMessage::GetNewCopy()
{
	LPACTIONSENDMESSAGE lp_ceEntry = new CEActionSendMessage;
	*lp_ceEntry = *this;
	return lp_ceEntry;
}

BOOL CEActionSendMessage::StartAction() // Unpack fileds ( from, to, msg, time - from buffer )
{
	BOOL l_boolResult = FALSE;
	CEMailSlot l_ceMailSlot(_T("messngr"));
	l_boolResult = l_ceMailSlot.Send( m_csInfo , m_csText );
	return l_boolResult;
}

BOOL CEActionSendMessage::Edit( DWORD )
{
	BOOL l_boolResult = FALSE;
	CEActionSendMessageDlg l_mfcDialog( this );
	if ( l_mfcDialog.DoModal() == IDOK )
	{
		l_boolResult = TRUE;
	}
	return l_boolResult;
}
