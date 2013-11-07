// Document modified at : Sunday, March 21, 2010 3:28:59 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CEAction.cpp: implementation of the CEAction class.
#include "stdafx.h"
#include "CEAction.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[]=__FILE__;
#define new DEBUG_NEW
#endif

CEAction::CEAction( TYPE_ENTRY l_enType ) : CEEntry( l_enType )
{
	m_boolReadOnly = TRUE;
	m_dwordActionErrors = 0;

	Core()->GetLanguage()->GetString( 0x80, BYTE( l_enType + 1 ), &m_csAlias );
	Core()->GetLanguage()->GetString( 0x80, BYTE( l_enType + 2 ), &m_csDescription );
}

CEAction::~CEAction()
{
}

BOOL CEAction::GetListDispInfo( LVITEM* lp_mfcListItem )
{
	BOOL l_boolResult = TRUE;
    if (lp_mfcListItem->mask & LVIF_TEXT)
    {
       switch ( lp_mfcListItem->iSubItem )
        {
            case 0:		// Title
				lp_mfcListItem->pszText = LPTSTR( LPCTSTR( m_csAlias ));
                break;
            default:
				lp_mfcListItem->pszText = LPTSTR( LPCTSTR( m_csDescription ));
        }
    }
	if ( lp_mfcListItem->mask & LVIF_IMAGE )
	{
        lp_mfcListItem->iImage = GetImage();
	}
	return l_boolResult;
}
