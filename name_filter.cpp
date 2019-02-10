// Document modified at : Thursday, May 13, 2010 9:13:20 PM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"
#include "name_filter.h"
#include "filter_dialog.h"
#include "shlwapi.h"

#define FILTER_VERSION 1

Filter::Filter() : Entry( TYPE_FILTER )
{
  m_boolReadOnly = FALSE;
  SetVersion( FILTER_VERSION );
}

Filter::~Filter()
{}

Filter& Filter::operator=( const Filter& l_ceEntry )
{
  Entry::operator = ( l_ceEntry );
  return *this;
}

BOOL Filter::CheckExtension( LPCTSTR lp_strExtension )
{
  return CompareAlias( lp_strExtension );
}

Filter::Filter( const Filter &l_ceEntry )
{
  *this = l_ceEntry;
}

int Filter::GetImage()
{
  return ICON_FILTER;
}

LPENTRY Filter::GetNewCopy()
{
  LPFILTER entryPtr = new Filter;
  *entryPtr = *this;
  return entryPtr;
}

BOOL Filter::Serialize( CArchive* mfcArchivePtr )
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

bool Filter::Save( picojson::object& entryObject )
{
  return Entry::Save( entryObject, FIELD_ALIAS );
}

BOOL Filter::GetListDispInfo( LVITEM* listItemPtr )
{
  BOOL result = TRUE;
  if ( listItemPtr->mask & LVIF_TEXT )
  {
    switch ( listItemPtr->iSubItem )
    {
      case 0:
        listItemPtr->pszText = LPTSTR( LPCTSTR( m_csAlias ));
        break;
    }
  }
  if ( listItemPtr->mask & LVIF_IMAGE )
  {
    listItemPtr->iImage = GetImage();
  }
  return result;
}

BOOL Filter::Edit( DWORD )
{
  BOOL result = FALSE;
  FilterDialog l_mfcDialog( this );
  if ( l_mfcDialog.DoModal() == IDOK )
  {
    result = TRUE;
  }
  return result;
}

BOOL Filter::Match( LPCTSTR lp_strFilename )
{
  return PathMatchSpec( lp_strFilename, GetAlias());
}

