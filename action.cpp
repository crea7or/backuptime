// Document modified at : Sunday, March 21, 2010 3:28:59 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CEAction.cpp: implementation of the CEAction class.
#include "stdafx.h"
#include "action.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

Action::Action( TYPE_ENTRY l_enType ) : Entry( l_enType )
{
  m_boolReadOnly = TRUE;
  m_dwordActionErrors = 0;

  Core()->GetLanguage()->GetString( 0x80, BYTE( l_enType + 1 ), &m_csAlias );
  Core()->GetLanguage()->GetString( 0x80, BYTE( l_enType + 2 ), &m_csDescription );
}

Action::~Action()
{}

BOOL Action::GetListDispInfo( LVITEM* listItemPtr )
{
  BOOL result = TRUE;
  if ( listItemPtr->mask & LVIF_TEXT )
  {
    switch ( listItemPtr->iSubItem )
    {
      case 0:		// Title
        listItemPtr->pszText = LPTSTR( LPCTSTR( m_csAlias ));
        break;
      default:
        listItemPtr->pszText = LPTSTR( LPCTSTR( m_csDescription ));
    }
  }
  if ( listItemPtr->mask & LVIF_IMAGE )
  {
    listItemPtr->iImage = GetImage();
  }
  return result;
}
