// Document modified at : Thursday, May 13, 2010 9:18:29 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CEEvent.cpp: implementation of the CEEvent class.
#include "stdafx.h"
#include "CEEvent.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[]=__FILE__;
#define new DEBUG_NEW
#endif

CEEvent::CEEvent( TYPE_ENTRY l_enType  ) : CEEntry( l_enType )
{
//	#ifndef _DEBUG
//	if ( Core()->GetRunTimeSet()->mp_strHardwareID == NULL )
//	{
//		throw 1;
//	}
//	#endif
}

CEEvent::~CEEvent()
{
}

CEEvent& CEEvent::operator=(const CEEvent & l_ceEvent )
{
	CEEntry::operator =( l_ceEvent );
	return *this;
}

CEEvent::CEEvent( const CEEvent &l_ceEvent ) // copy
{ 
	*this = l_ceEvent;
}


BOOL CEEvent::GetListDispInfo( LVITEM* lp_mfcListItem )
{
	BOOL l_boolResult = FALSE;
    if (lp_mfcListItem->mask & LVIF_TEXT)
    {
       switch ( lp_mfcListItem->iSubItem )
        {
            case 0:		// Title
				lp_mfcListItem->pszText = LPTSTR( LPCTSTR( m_csAlias ));
                break;
            case 1:		// Type
				lp_mfcListItem->pszText = LPTSTR( LPCTSTR( m_csInfo ));
                break;
            case 2:		// Descr
				lp_mfcListItem->pszText = LPTSTR( LPCTSTR( m_csDescription ));
        }
    }
	return l_boolResult;
}
