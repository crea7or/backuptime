// Document modified at : Thursday, May 13, 2010 9:13:20 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CEFilter.cpp: implementation of the CEFilter class.
#include "stdafx.h"
#include "CEFilter.h"
#include "CEFilterDlg.h"
#include "Shlwapi.h"

#define FILTER_VERSION 1

CEFilter::CEFilter() : Entry( TYPE_FILTER )
{
  m_boolReadOnly = FALSE;
  SetVersion( FILTER_VERSION );
}

CEFilter::~CEFilter()
{}

CEFilter& CEFilter::operator=( const CEFilter& l_ceEntry )
{
  Entry::operator = ( l_ceEntry );
  return *this;
}

BOOL CEFilter::CheckExtension( LPCTSTR lp_strExtension )
{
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
  LPFILTER entryPtr = new CEFilter;
  *entryPtr = *this;
  return entryPtr;
}

BOOL CEFilter::Serialize( CArchive* mfcArchivePtr )
{
  BOOL result = TRUE;
  Entry::Serialize( mfcArchivePtr );
  if ( mfcArchivePtr->IsLoading())
  {
    if ( GetVersion() == 0 )
    {
      m_csAlias = _T( "*." ) + m_csAlias;
    }
  }
  SetVersion( FILTER_VERSION );
  return result;
}

bool CEFilter::Save( picojson::object& entryObject )
{
  return Entry::Save( entryObject, FIELD_ALIAS );
}

BOOL CEFilter::GetListDispInfo( LVITEM* lp_mfcListItem )
{
  BOOL result = TRUE;
  if ( lp_mfcListItem->mask & LVIF_TEXT )
  {
    switch ( lp_mfcListItem->iSubItem )
    {
      case 0:
        lp_mfcListItem->pszText = LPTSTR( LPCTSTR( m_csAlias ));
        break;
    }
  }
  if ( lp_mfcListItem->mask & LVIF_IMAGE )
  {
    lp_mfcListItem->iImage = GetImage();
  }
  return result;
}

BOOL CEFilter::Edit( DWORD )
{
  BOOL result = FALSE;
  CEFilterDlg l_mfcDialog( this );
  if ( l_mfcDialog.DoModal() == IDOK )
  {
    result = TRUE;
  }
  return result;
}

BOOL CEFilter::Match( LPCTSTR lp_strFilename )
{
  return PathMatchSpec( lp_strFilename, GetAlias());
}

