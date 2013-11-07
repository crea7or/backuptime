// Document modified at : Sunday, May 02, 2010 7:36:26 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CEAction7Zip.h: interface for the CEAction7Zip class.
#pragma once

#include "CEAction.h"

class CEAction7Zip : public CEAction , public CEAdvancedFilter
{
public:
	CEAction7Zip();
	virtual ~CEAction7Zip();

	CEAction7Zip& operator=(const CEAction7Zip& l_ceAction );
	CEAction7Zip( const CEAction7Zip &l_ceAction );

	LPENTRY GetNewCopy();

	BOOL StartAction();
	BOOL Edit( DWORD );

	LPFOLDERSCONTAINER CEAction7Zip::GetSourceFolders()
	{
		return &m_ceSourceFolders;
	}
	
	LPFOLDERSCONTAINER CEAction7Zip::GetDestinationFolders()
	{
		return &m_ceDestinationFolders;
	}

	virtual BOOL Serialize( CArchive* lp_mfcArchive );

protected:

	CEFoldersContainer m_ceSourceFolders;
	CEFoldersContainer m_ceDestinationFolders;
	
	CEAction7Zip* mp_ceParentCopy;


};


typedef CEAction7Zip* LPACTION7ZIP;