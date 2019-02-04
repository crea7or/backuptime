// Document modified at : Thursday, May 13, 2010 9:18:29 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CEEvent.cpp: implementation of the CEEvent class.
#include "stdafx.h"
#include "event.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

Event::Event( TYPE_ENTRY l_enType ) : Entry( l_enType )
{}

Event::~Event()
{}

Event& Event::operator=( const Event & l_ceEvent )
{
  Entry::operator =( l_ceEvent );
  return *this;
}

Event::Event( const Event &l_ceEvent ) // copy
{
  *this = l_ceEvent;
}

BOOL Event::GetListDispInfo( LVITEM* lp_mfcListItem )
{
  BOOL l_boolResult = FALSE;
  if ( lp_mfcListItem->mask & LVIF_TEXT )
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
