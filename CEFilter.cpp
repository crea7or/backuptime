// Document modified at : Thursday, May 13, 2010 9:13:20 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CEFilter.cpp: implementation of the CEFilter class.
#include "stdafx.h"
#include "CEFilter.h"
#include "CEFilterDlg.h"
#include "Shlwapi.h"

#define FILTER_VERSION 1

CEFilter::CEFilter() : CEEntry( TYPE_FILTER )
{
  m_boolReadOnly = FALSE;
  SetVersion( FILTER_VERSION );
  //	#ifndef _DEBUG
  //	if ( Core()->GetRunTimeSet()->mp_strHardwareID == NULL )
  //	{
  //		throw 1;
  //	}
  //	#endif
}

CEFilter::~CEFilter()
{}

CEFilter& CEFilter::operator=( const CEFilter& l_ceEntry )
{
  CEEntry::operator = ( l_ceEntry );
  return *this;
}


BOOL CEFilter::CheckExtension( LPCTSTR lp_strExtension )
{
  //	BOOL l_boolRetun = FALSE;
  //	if ( m_csAlias.CompareNoCase( lp_strExtension ) == 0 )
  //	{
  //		l_boolRetun = TRUE;
  //	}
  //	return l_boolRetun;
  return CompareAlias( lp_strExtension );
}

CEFilter::CEFilter( const CEFilter &l_ceEntry )
{
  *this = l_ceEntry;
}

int CEFilter::GetImage()
{
  return ICON_FILTER;
}

LPENTRY CEFilter::GetNewCopy()
{
  LPFILTER lp_ceEntry = new CEFilter;
  *lp_ceEntry = *this;
  return lp_ceEntry;
}

BOOL CEFilter::Serialize( CArchive* lp_mfcArchive )
{
  BOOL l_boolResult = TRUE;
  CEEntry::Serialize( lp_mfcArchive );
  if ( lp_mfcArchive->IsLoading())
  {
    if ( GetVersion() == 0 )
    {
      m_csAlias = _T( "*." ) + m_csAlias;
    }
  }
  SetVersion( FILTER_VERSION );
  return l_boolResult;
}

BOOL CEFilter::GetListDispInfo( LVITEM* lp_mfcListItem )
{
  BOOL l_boolResult = TRUE;
  //	m_csDescription = _T( "*." ) + m_csAlias;
  if ( lp_mfcListItem->mask & LVIF_TEXT )
  {
    switch ( lp_mfcListItem->iSubItem )
    {
      //            case 0:		// Title
      //				lp_mfcListItem->pszText = LPTSTR( LPCTSTR( m_csDescription ));
      //             break;
      case 0:
        lp_mfcListItem->pszText = LPTSTR( LPCTSTR( m_csAlias ));
        break;
    }
  }
  if ( lp_mfcListItem->mask & LVIF_IMAGE )
  {
    lp_mfcListItem->iImage = GetImage();
  }
  return l_boolResult;
}

BOOL CEFilter::Edit( DWORD )
{
  BOOL l_boolResult = FALSE;
  CEFilterDlg l_mfcDialog( this );
  if ( l_mfcDialog.DoModal() == IDOK )
  {
    l_boolResult = TRUE;
  }
  return l_boolResult;
}

BOOL CEFilter::Match( LPCTSTR lp_strFilename )
{
  return PathMatchSpec( lp_strFilename, GetAlias());
}

