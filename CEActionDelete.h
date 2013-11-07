// Document modified at : Wednesday, February 07, 2007 12:55:10 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CEActionDelete.h: interface for the CEActionDelete class.
#pragma once

#include "CEAction.h"

class CEActionDelete : public CEAction  
{
public:
	CEActionDelete();
	virtual ~CEActionDelete();

	CEActionDelete& operator=(const CEActionDelete& l_ceAction );
	CEActionDelete( const CEActionDelete &l_ceAction );

	LPENTRY GetNewCopy();

	BOOL StartAction();
	BOOL Edit( DWORD );

	LPFOLDERSCONTAINER GetSourceFolders()
	{
		return &m_ceSourceFolders;
	};

	virtual BOOL Serialize( CArchive* lp_mfcArchive );

	BOOL GetOptionDeleteFolders()
	{
		return m_boolDeleteFolders;
	};
	void SetOptionDeleteFolders( const BOOL l_boolDeleteFolders )
	{
		m_boolDeleteFolders = l_boolDeleteFolders;
	};

	BOOL GetOptionDeleteReadOnly()
	{
		return m_boolDeleteReadOnly;
	}
	void SetOptionDeleteReadOnly( const BOOL l_boolDelereReadOnly )
	{
		m_boolDeleteReadOnly = l_boolDelereReadOnly;
	}

protected:

	CEFoldersContainer m_ceSourceFolders;
	BOOL m_boolDeleteFolders;
	BOOL m_boolDeleteReadOnly;

};

typedef CEActionDelete* LPACTIONDELETE;
