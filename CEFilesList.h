// Document modified at : Sunday, March 28, 2010 5:28:02 AM , by user : Pavel Sokolov , from computer : CREA7OR
// CEFilesList.h: interface for the CEFilesList class.
#pragma once

class CEFilesList  
{
public:
	CEFilesList();
	virtual ~CEFilesList();

	BOOL AddFile(  LPITEMFILE lp_ceItem, LPCTSTR lp_strToFileName ) = 0;

	void SetRootItem( LPITEMROOT lp_ceRoot )
	{
		mp_ceRootItem = lp_ceRoot;
	}

protected:

	LPITEMROOT mp_ceRootItem;

};

typedef CEFilesList* LPFILESLIST;
